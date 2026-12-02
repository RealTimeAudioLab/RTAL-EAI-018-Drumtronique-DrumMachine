// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#include "DT_Seq.h"
#include "DT_ClockDisplay.h"
#include "Board.h"
#include <Arduino.h>
#include <SD.h>
#include <stdio.h>
#include <stdlib.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif
namespace {
DTSeqCore seq;portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
DTClockDisplay clockDisplay;portMUX_TYPE clockDisplayMux=portMUX_INITIALIZER_UNLOCKED;
struct Guard {Guard(){portENTER_CRITICAL(&mux);}~Guard(){portEXIT_CRITICAL(&mux);}};
int songReq=0; bool patternIo=false,songIo=false,cachePending=false,cacheBusy=false; uint32_t cacheGeneration=0;
uint8_t cacheDone=0,cacheTotal=0; int16_t cacheError=-1;
struct CacheEntry {uint8_t slot=255; DTCachedPattern *data=nullptr;};
CacheEntry cacheBanks[2][16]; uint8_t activeBank=0;
struct KitCacheEntry {uint8_t slot=255; DTKitPayload data{};};
KitCacheEntry kitBanks[2][16]; const DTKitPayload *kitRows[16]{}; bool cacheKitError=false;
// Called with mux held, only while stopped. Cache pointers remain immutable during playback.
void invalidateCache(){++cacheGeneration;seq.songReady=!seq.hasStoredPatterns()&&!seq.hasSongKits();seq.songCacheStale=false;cacheKitError=false;cachePending=!seq.songReady;cacheDone=cacheTotal=0;cacheError=-1;bool seen[128]{};for(unsigned i=0;i<seq.song.length;i++){auto id=seq.song.pattern[i];if(id<128&&!seen[id]){seen[id]=true;++cacheTotal;}}if(seq.song.settings.kitMode==1)++cacheTotal;else if(seq.song.settings.kitMode==2){memset(seen,0,sizeof(seen));for(unsigned i=0;i<seq.song.length;i++){auto id=seq.songKit(i);if(!seen[id]){seen[id]=true;++cacheTotal;}}}}

static uint8_t songSlot=0, songTarget=0;
static char songName[24]="INIT SONG";
static bool songNameDirty=false,songStored=false;
static DTSongPreview songPreview{255,false,{}};
static uint32_t songPreviewGeneration=0;
static bool songPreviewRequested=false;
struct PendingSong {DTSong data; bool enabled=false, external=false, load=false, preservePosition=false; uint8_t target=0, bank=0, mode=1; char name[24]{}; const DTCachedPattern *rows[16]{}; const DTKitPayload *kits[16]{};};
static PendingSong staged; static bool stageRequested=false,stageReady=false,stageCommitted=false,stageLoading=false; static uint32_t stageGeneration=0; static uint8_t switchMode=1; static uint16_t perfMute=0,perfSolo=0;
static bool patternQueued=false,patternCommitted=false,patternLiveLoad=false; static uint8_t queuedPattern=0;
static uint16_t rollMask=0; static uint8_t rollRate=0,rollRemaining=0; static uint64_t rollAt=0,rollSpacing=0;
uint8_t slot=0;bool ready=false;int req=0;uint8_t reqSlot=0;int preview=-1;char status[64]="SD not initialized";
constexpr char DIR[]="/RTAL_DRUMTRONIQUE/PATTERNS";
struct Header{uint32_t magic;uint16_t version,size;uint32_t payload,crc;};static_assert(sizeof(Header)==16,"header ABI");
// SD task only; static scratch buffers avoid > 25 KB stack growth.
struct PatternFile {DTPattern p;DTAdvanced a;};
static_assert(offsetof(PatternFile,a)==sizeof(DTPattern),"payload layout");
constexpr size_t V2_BYTES=sizeof(DTPattern)+sizeof(DTAdvanced);
static PatternFile io; // internal snapshot, copied under sequencer lock
static DTMultiLocks *ioLocks=nullptr,*verifyLocks=nullptr;
static bool allocLocks(DTMultiLocks *&m){if(m)return true;
#if defined(ARDUINO_ARCH_ESP32)
 m=(DTMultiLocks*)heap_caps_calloc(1,sizeof(DTMultiLocks),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 m=(DTMultiLocks*)calloc(1,sizeof(DTMultiLocks));
#endif
 return m!=nullptr;}
constexpr size_t V3_BYTES=V2_BYTES+sizeof(DTMultiLocks);
static PatternFile *verify=nullptr; // SD only, preferably PSRAM
bool allocateVerify(){if(verify)return true;
#if defined(ARDUINO_ARCH_ESP32)
 verify=(PatternFile*)heap_caps_malloc(sizeof(PatternFile),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#endif
 if(!verify)verify=(PatternFile*)malloc(sizeof(PatternFile));return verify!=nullptr;
}
uint32_t crcUpdate(uint32_t c,const void *ptr,size_t n){auto p=(const uint8_t*)ptr;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u & (0u-(c&1)));}return c;}
uint32_t crcFile(const PatternFile &p,const DTMultiLocks *m,size_t n){uint32_t c=crcUpdate(~0u,&p,n>V2_BYTES?V2_BYTES:n);if(n==V3_BYTES)c=crcUpdate(c,m,sizeof(*m));return ~c;}
void path(char *b,uint8_t s,const char *ext){snprintf(b,64,"%s/P%03u.%s",DIR,s,ext);}
// Control-task-only internal SRAM bounce buffer: never hand PSRAM to SD/SPI.
static uint8_t sdBlock[1024] __attribute__((aligned(4)));
enum class SdError {None, NoSD, Missing, Open, Size, Read, CRC, Format, Memory, Write, Verify, Backup, Rename, Busy};
static SdError sdError=SdError::None;
static bool recoveredBackup=false;
static uint16_t savedVersion=0;
const char *errorText(){switch(sdError){case SdError::None:return "OK";case SdError::NoSD:return "NO SD";case SdError::Missing:return "FILE NOT FOUND";case SdError::Open:return "OPEN ERROR";case SdError::Size:return "SIZE ERROR";case SdError::Read:return "READ ERROR";case SdError::CRC:return "CRC ERROR";case SdError::Format:return "FORMAT ERROR";case SdError::Memory:return "PSRAM ERROR";case SdError::Write:return "WRITE ERROR";case SdError::Verify:return "VERIFY ERROR";case SdError::Backup:return "BACKUP ERROR";case SdError::Rename:return "RENAME ERROR";case SdError::Busy:return "SNAPSHOT CHANGED";}return "UNKNOWN";}
bool fail(SdError e){sdError=e;return false;}
bool readBlock(File &f,void *dst,size_t n){auto *p=(uint8_t*)dst;while(n){size_t k=n>sizeof(sdBlock)?sizeof(sdBlock):n;if(f.read(sdBlock,k)!=k)return fail(SdError::Read);memcpy(p,sdBlock,k);p+=k;n-=k;}return true;}
bool writeBlock(File &f,const void *src,size_t n){auto *p=(const uint8_t*)src;while(n){size_t k=n>sizeof(sdBlock)?sizeof(sdBlock):n;memcpy(sdBlock,p,k);if(f.write(sdBlock,k)!=k)return fail(SdError::Write);p+=k;n-=k;}return true;}
bool retryable(){return sdError==SdError::Read||sdError==SdError::Open||sdError==SdError::CRC||sdError==SdError::Size;}
// Retry from a new file handle, never continue a partially read payload.
template<class Fn> bool retryRead(Fn fn){if(fn())return true;if(!retryable())return false;
#if defined(ARDUINO_ARCH_ESP32)
 vTaskDelay(1);
#endif
 return fn();}
bool openRead(File &f,const char *name){f=SD.open(name,FILE_READ);if(!f)return fail(SD.exists(name)?SdError::Open:SdError::Missing);sdError=SdError::None;return true;}
bool readOnce(const char *name,PatternFile &p,DTMultiLocks *m){
 File f;if(!openRead(f,name))return false;Header h{};
 if(!readBlock(f,&h,sizeof(h))){f.close();return false;}
 if(h.magic!=0x50544452||h.size!=16||h.version<1||h.version>3){f.close();return fail(SdError::Format);}
 size_t expected=h.version==1?sizeof(DTPattern):h.version==2?V2_BYTES:V3_BYTES;
 if(h.payload!=expected||f.size()!=sizeof(h)+expected){f.close();return fail(SdError::Size);}
 if(h.version==3&&!m){f.close();return fail(SdError::Memory);}
 memset(&p.a,0,sizeof(p.a));if(m)memset(m,0,sizeof(*m));
 bool ok=readBlock(f,&p.p,sizeof(p.p))&&(h.version<2||readBlock(f,&p.a,sizeof(p.a)))&&(h.version<3||readBlock(f,m,sizeof(*m)));f.close();if(!ok)return false;
 if(h.crc!=crcFile(p,m,h.payload))return fail(SdError::CRC);
 if(!dtPatternValid(p.p)||!dtAdvancedValid(p.a)||(m&&!dtMultiValid(*m)))return fail(SdError::Format);return true;
}
bool read(const char *name,PatternFile &p,DTMultiLocks *m){return retryRead([&]{return readOnce(name,p,m);});}
bool readSlot(uint8_t s,PatternFile &p,DTMultiLocks *m){recoveredBackup=false;char b[64];path(b,s,"rtp");if(read(b,p,m))return true;auto primary=sdError;path(b,s,"bak");if(read(b,p,m)){recoveredBackup=true;return true;}if(primary!=SdError::Missing)sdError=primary;return false;}
bool allZero(const void *ptr,size_t n){auto p=(const uint8_t*)ptr;while(n--)if(*p++)return false;return true;}
uint16_t compactVersion(const PatternFile &p,const DTMultiLocks &m){if(!allZero(&m,sizeof(m)))return 3;return allZero(&p.a,sizeof(p.a))?1:2;}
// Validate new temporary file before changing any existing file. On uncertain
// I/O failures leave old main and backup untouched. Corrupt main may only be
// replaced if a validated backup exists. Never overwrite that backup.
template<class Validate> bool publish(const char *b,const char *tmp,const char *bak,Validate valid){
 if(SD.exists(b)){
  if(valid(b)){if(SD.exists(bak)&&!SD.remove(bak))return fail(SdError::Backup);if(!SD.rename(b,bak))return fail(SdError::Backup);}
  else {auto e=sdError;if(e!=SdError::CRC&&e!=SdError::Format&&e!=SdError::Size)return fail(e);if(!valid(bak))return fail(SdError::Backup);if(!SD.remove(b))return fail(SdError::Backup);}
 }
 if(!SD.rename(tmp,b)){if(SD.exists(bak)&&!SD.exists(b))SD.rename(bak,b);return fail(SdError::Rename);}sdError=SdError::None;return true;
}
bool save(uint8_t s,const PatternFile &p){
 if(!allocateVerify()||!allocLocks(verifyLocks)||!ioLocks)return fail(SdError::Memory);
 char b[64],tmp[64],bak[64];path(b,s,"rtp");path(tmp,s,"tmp");path(bak,s,"bak");
 if(SD.exists(tmp)&&!SD.remove(tmp))return fail(SdError::Write);File f=SD.open(tmp,FILE_WRITE);if(!f)return fail(SdError::Write);
 uint16_t v=compactVersion(p,*ioLocks);uint32_t n=v==1?sizeof(DTPattern):v==2?V2_BYTES:V3_BYTES;
 Header h{0x50544452,v,16,n,crcFile(p,ioLocks,n)};
 bool ok=writeBlock(f,&h,sizeof(h))&&writeBlock(f,&p.p,sizeof(p.p))&&(v<2||writeBlock(f,&p.a,sizeof(p.a)))&&(v<3||writeBlock(f,ioLocks,sizeof(*ioLocks)));f.flush();f.close();
 if(ok){ok=read(tmp,*verify,verifyLocks);if(ok&&(memcmp(&p,verify,V2_BYTES)||memcmp(ioLocks,verifyLocks,sizeof(*ioLocks))))ok=fail(SdError::Verify);}
 if(ok)ok=publish(b,tmp,bak,[&](const char *name){return read(name,*verify,verifyLocks);});
 if(!ok){SD.remove(tmp);return false;}savedVersion=v;return true;
}
bool readSongKit(uint8_t id,DTKitPayload &k){
 for(const char *ext:{"rtd","bak"}){char path[64];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/KITS/K%03u.%s",id,ext);File f=SD.open(path,FILE_READ);if(!f)continue;Header h{};bool ok=f.size()==sizeof(h)+sizeof(k)&&readBlock(f,&h,sizeof(h))&&h.magic==0x4B544452&&h.version==1&&h.size==16&&h.payload==sizeof(k)&&readBlock(f,&k,sizeof(k))&&h.crc==~crcUpdate(~0u,&k,sizeof(k));f.close();if(ok&&dtKitPayloadValid(k))return true;}return false;
}
DTCachedPattern *allocCache(){
#if defined(ARDUINO_ARCH_ESP32)
 return (DTCachedPattern*)heap_caps_malloc(sizeof(DTCachedPattern),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 return (DTCachedPattern*)malloc(sizeof(DTCachedPattern));
#endif
}
// Control task only. Publish the row pointers only after all files have passed CRC and validation.
void prepareSong(){
 DTSong snapshot;uint32_t gen;
 {Guard g;if(!cachePending||seq.running)return;cachePending=false;cacheBusy=true;gen=cacheGeneration;snapshot=seq.song;cacheDone=cacheTotal=0;cacheError=-1;
  bool seen[128]{};for(unsigned i=0;i<snapshot.length;i++){auto id=snapshot.pattern[i];if(id<128&&!seen[id]){seen[id]=true;++cacheTotal;}}if(snapshot.settings.kitMode==1)++cacheTotal;else if(snapshot.settings.kitMode==2){memset(seen,0,sizeof(seen));for(unsigned i=0;i<snapshot.length;i++){auto id=snapshot.settings.rowKit[i];if(!seen[id]){seen[id]=true;++cacheTotal;}}}snprintf(status,sizeof(status),"SONG PRELOAD 0/%u",cacheTotal);}
 auto &cache=cacheBanks[activeBank];auto &kitCache=kitBanks[activeBank];
 bool wanted[128]{};for(unsigned i=0;i<snapshot.length;i++)if(snapshot.pattern[i]<128)wanted[snapshot.pattern[i]]=true;
 for(auto &e:cache)if(e.data&&(e.slot>=128||!wanted[e.slot])){free(e.data);e.data=nullptr;e.slot=255;}
 const DTCachedPattern *rows[16]{};bool ok=true;int failed=-1;
 for(unsigned i=0;i<snapshot.length;i++){
  uint8_t id=snapshot.pattern[i];if(id==255)continue;
  bool duplicate=false;for(unsigned j=0;j<i;j++)if(snapshot.pattern[j]==id){rows[i]=rows[j];duplicate=true;break;}if(duplicate)continue;
  CacheEntry *entry=nullptr;for(auto &e:cache)if(e.data&&e.slot==id){entry=&e;break;}
  if(!entry){for(auto &e:cache)if(!e.data){entry=&e;break;}
   if(!entry||!ready){fail(!ready?SdError::NoSD:SdError::Memory);ok=false;failed=id;break;}auto *data=allocCache();if(!data){fail(SdError::Memory);ok=false;failed=id;break;}
   if(!readSlot(id,io,&data->multi)){free(data);ok=false;failed=id;break;}
   data->p=io.p;data->adv=io.a;entry->slot=id;entry->data=data;
  }
  rows[i]=entry->data;
  {Guard g;if(gen!=cacheGeneration){cacheBusy=false;return;}++cacheDone;snprintf(status,sizeof(status),"SONG PRELOAD %u/%u P%03u",cacheDone,cacheTotal,id);}
#if defined(ARDUINO_ARCH_ESP32)
  vTaskDelay(1); // allow idle/WDT service between validated files
#endif
 }
 const DTKitPayload *krows[16]{};bool kitFail=false;unsigned used=0;
 if(ok&&snapshot.settings.kitMode)for(unsigned i=0;i<snapshot.length;i++){uint8_t id=snapshot.settings.kitMode==1?snapshot.settings.kit:snapshot.settings.rowKit[i];unsigned j=0;for(;j<used;j++)if(kitCache[j].slot==id)break;if(j==used){if(!readSongKit(id,kitCache[j].data)){ok=false;kitFail=true;failed=id;break;}kitCache[j].slot=id;++used;{Guard g;if(gen!=cacheGeneration){cacheBusy=false;return;}++cacheDone;snprintf(status,sizeof(status),"SONG PRELOAD %u/%u K%03u",cacheDone,cacheTotal,id);}}krows[i]=&kitCache[j].data;}
 {Guard g;cacheBusy=false;if(gen!=cacheGeneration)return;cacheError=failed;cacheKitError=kitFail;if(ok){memcpy(seq.songCache,rows,sizeof(rows));memcpy(kitRows,krows,sizeof(krows));seq.songReady=true;snprintf(status,sizeof(status),"SONG READY %u ITEMS",cacheTotal);}else{seq.songReady=false;snprintf(status,sizeof(status),"%c%03d FAILED - %s / PLAY blocked",kitFail?'K':'P',failed,kitFail?"KIT ERROR":errorText());}}
}
void result(const char *action,uint8_t s,bool ok){Guard g;if(ok&&action[0]=='S')snprintf(status,sizeof(status),"SAVE P%03u: OK V%u",s,savedVersion);else snprintf(status,sizeof(status),"%s P%03u: %s%s",action,s,ok?(recoveredBackup?"BACKUP OK":"OK"):"FAILED - ",ok?"":errorText());}
}
// Swap prepared PSRAM tables at load; audio never sees a partially loaded table.
static void installPattern(){auto old=seq.multi;seq.multi=ioLocks;ioLocks=old;seq.replace(io.p,&io.a);}
// io/ioLocks are reserved by patternIo until commit/cancel. Only the bounded
// 12.9 KB internal pattern/advanced copy and PSRAM lock pointer swap occur here.
static void commitPattern(){
 bool running=seq.running,pending=seq.pending,first=seq.first;auto due=seq.due, pd=seq.pendingDue;auto ticks=seq.ticks;
 installPattern();slot=queuedPattern;
 if(running){seq.running=true;seq.due=due;seq.pendingDue=pd;seq.pending=pending;seq.first=first;seq.ticks=ticks;}
 patternQueued=false;patternIo=false;patternLiveLoad=false;seq.songBlocked=false;patternCommitted=true;
}
static bool snapshotPattern(uint32_t &rev){
 if(!ioLocks)return fail(SdError::Memory);{Guard g;if(!seq.multi)return fail(SdError::Memory);io.p=seq.p;io.a=seq.adv;rev=seq.revision;}
 // Bound each critical section to one track (1536 bytes), reject a torn snapshot.
 for(unsigned v=0;v<4;v++)for(unsigned t=0;t<10;t++){Guard g;if(seq.revision!=rev)return false;memcpy(ioLocks->step[v][t],seq.multi->step[v][t],sizeof(ioLocks->step[v][t]));}
 {Guard g;return seq.revision==rev;}
}
void dtSeqBegin(){DTMultiLocks *active=nullptr;bool memory=allocLocks(active)&&allocLocks(ioLocks);if(!memory){free(active);free(ioLocks);active=ioLocks=nullptr;} {Guard g;seq.multi=active;}ready=Board::sdReady();if(ready&&!SD.exists("/RTAL_DRUMTRONIQUE"))ready=SD.mkdir("/RTAL_DRUMTRONIQUE");if(ready&&!SD.exists(DIR))ready=SD.mkdir(DIR);bool ok=ready&&readSlot(0,io,ioLocks);{Guard g;if(ok)installPattern();seq.song.settings.tempoMode=0;seq.song.settings.kitMode=1;seq.song.settings.setBpm(seq.p.tempo);seq.song.settings.swingMode=0;seq.song.settings.swing=seq.p.swing;invalidateCache();snprintf(status,sizeof(status),"%s",ok?"P000 loaded":ready?"Internal pattern / SD ready":"Internal pattern / no SD");if(!memory)snprintf(status,sizeof(status),"MULTI LOCK PSRAM FAILED - SAVE disabled");}}
// V1/V2 are fixed legacy byte layouts. V3 appends sixteen pattern references.
// V4 appends byte-only kit/tempo/swing settings; defaults reproduce legacy behavior.
struct SongFile { uint8_t length=4,loop=1,var[16]={0,1,2,3},repeats[16]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}; uint8_t enabled=0; char name[24]="INIT SONG"; uint8_t pattern[16]={255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255}; DTSongSettings settings{}; uint8_t sync=255; };
static_assert(sizeof(DTSong)==105 && sizeof(SongFile)==131 && offsetof(SongFile,pattern)==59,"song ABI");
static DTSong decodeSong(const SongFile &s){DTSong d;d.length=s.length;d.loop=s.loop;memcpy(d.var,s.var,16);memcpy(d.repeats,s.repeats,16);memcpy(d.pattern,s.pattern,16);d.settings=s.settings;return d;}
static void encodeSong(SongFile &s,const DTSong &d){s.length=d.length;s.loop=d.loop;memcpy(s.var,d.var,16);memcpy(s.repeats,d.repeats,16);memcpy(s.pattern,d.pattern,16);s.settings=d.settings;}
static bool readSongOnce(const char *name,SongFile &s){
 File f;if(!openRead(f,name))return false;Header h{};s=SongFile{};
 if(!readBlock(f,&h,sizeof(h))){f.close();return false;}
 if(h.magic!=0x47534452||h.size!=16||h.version<1||h.version>5){f.close();return fail(SdError::Format);}
 const size_t sizes[]={34,59,75,130,sizeof(SongFile)};
 if(h.payload!=sizes[h.version-1]||f.size()!=sizeof(h)+h.payload){f.close();return fail(SdError::Size);}
 bool ok=readBlock(f,&s,h.payload);f.close();if(!ok)return false;
 if(h.crc!=~crcUpdate(~0u,&s,h.payload))return fail(SdError::CRC);
 if(!dtSongValid(decodeSong(s))||s.enabled>1||(h.version==5&&s.sync>1)||!memchr(s.name,0,24)||!s.name[0])return fail(SdError::Format);
 if(h.version<3)for(auto v:s.var)if(v>3)return fail(SdError::Format);return true;
}
static bool readSong(const char *name,SongFile &s){return retryRead([&]{return readSongOnce(name,s);});}
static bool readSongPair(const char *b,const char *bak,SongFile &s){recoveredBackup=false;if(readSong(b,s))return true;auto e=sdError;if(readSong(bak,s)){recoveredBackup=true;return true;}if(e!=SdError::Missing)sdError=e;return false;}
// A song file is at most 147 bytes. Validate only this file, not its referenced
// patterns. The control task owns SD access and the result has its own status.
void dtSongPreview(uint8_t target){
 if(target>=128)return;
 Guard g;++songPreviewGeneration;songPreviewRequested=true;
 songPreview.slot=target;songPreview.pending=true;songPreview.text[0]=0;
}
void dtSongPreviewView(DTSongPreview &v){Guard g;v=songPreview;}
static void serviceSongPreview(){
 uint8_t target;uint32_t generation;
 {Guard g;if(!songPreviewRequested)return;target=songPreview.slot;generation=songPreviewGeneration;songPreviewRequested=false;}
 char b[64],bak[64],text[40];SongFile s{};
 snprintf(b,sizeof(b),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.rts",target);
 snprintf(bak,sizeof(bak),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.bak",target);
 sdError=SdError::NoSD;bool ok=ready&&readSongPair(b,bak,s);
 if(ready&&!ok&&target==0&&!SD.exists(b)&&!SD.exists(bak))ok=readSongPair("/RTAL_DRUMTRONIQUE/SONG.rts","/RTAL_DRUMTRONIQUE/SONG.bak",s);
 snprintf(text,sizeof(text),"%s%s",ok?s.name:sdError==SdError::Missing?"EMPTY":errorText(),ok&&recoveredBackup?" [BAK]":"");
 {Guard g;if(generation==songPreviewGeneration){songPreview.pending=false;strncpy(songPreview.text,text,sizeof(songPreview.text)-1);songPreview.text[sizeof(songPreview.text)-1]=0;}}
}
static void songStorage(int op,uint8_t target){
 char b[64],tmp[64],bak[64];snprintf(b,sizeof(b),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.rts",target);snprintf(tmp,sizeof(tmp),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.tmp",target);snprintf(bak,sizeof(bak),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.bak",target);
 SongFile s{},check{};bool ok=false;bool dir=ready&&(SD.exists("/RTAL_DRUMTRONIQUE/SONGS")||SD.mkdir("/RTAL_DRUMTRONIQUE/SONGS"));
 if(dir&&op==1){ok=readSongPair(b,bak,s);if(!ok&&target==0&&!SD.exists(b)&&!SD.exists(bak))ok=readSongPair("/RTAL_DRUMTRONIQUE/SONG.rts","/RTAL_DRUMTRONIQUE/SONG.bak",s);if(ok){Guard g;if(seq.running){staged=PendingSong{};staged.data=decodeSong(s);staged.enabled=s.enabled;staged.external=s.sync==255?seq.external:s.sync;staged.target=target;staged.load=true;++stageGeneration;staged.mode=switchMode;memcpy(staged.name,s.name,24);stageRequested=true;}else{if(s.sync!=255)seq.setExternal(s.sync);seq.song=decodeSong(s);invalidateCache();seq.songMode=s.enabled;seq.songPos=seq.songRepeat=seq.songPart=0;seq.songEnded=false;seq.next=0;seq.firstBar=true;seq.resetTracks();if(seq.songMode)seq.variation=seq.songVariation(0,0);else seq.variation=seq.requestedVar;if(seq.songMode&&(seq.hasStoredPatterns()||seq.rec==3))seq.rec=0;songSlot=target;songStored=true;memcpy(songName,s.name,24);songNameDirty=false;}}}
 else if(dir&&op==2){{Guard g;encodeSong(s,seq.song);s.enabled=seq.songMode;s.sync=seq.external;memcpy(s.name,songName,24);}if(!SD.exists(tmp)||SD.remove(tmp)){File f=SD.open(tmp,FILE_WRITE);if(f){Header h{0x47534452,5,16,sizeof(s),~crcUpdate(~0u,&s,sizeof(s))};ok=writeBlock(f,&h,sizeof(h))&&writeBlock(f,&s,sizeof(s));f.flush();f.close();if(ok){ok=readSong(tmp,check);if(ok&&memcmp(&s,&check,sizeof(s)))ok=fail(SdError::Verify);}if(ok)ok=publish(b,tmp,bak,[&](const char *name){return readSong(name,check);});}else fail(SdError::Write);}else fail(SdError::Write);if(!ok)SD.remove(tmp);if(ok){Guard g;songSlot=target;songStored=true;songNameDirty=false;}}

 if(!dir)fail(SdError::NoSD);Guard g;songIo=false;seq.songBlocked=false;snprintf(status,sizeof(status),"S%03u %s: %s%s",target,op==1?"LOAD":"SAVE",ok?(op==1&&recoveredBackup?"BACKUP OK":"OK"):"FAILED - ",ok?"":errorText());
}
// Song name is metadata only; it is not read by the audio scheduler.
// Allow renaming during playback/preload, but never during a pending song SAVE/LOAD.
bool dtSongRename(const char *name){
 if(!name||!name[0])return false;
 char next[24]{};strncpy(next,name,sizeof(next)-1);
 Guard g;if(songIo||stageRequested||stageReady||stageLoading)return false;
 if(strcmp(next,songName)){memcpy(songName,next,sizeof(songName));songNameDirty=true;
  snprintf(status,sizeof(status),"SONG NAME CHANGED - SAVE twice");}
 return true;
}
// Build the inactive cache entirely on the control task. No active pointer is modified.
static void prepareLiveSong(){
 PendingSong candidate;uint32_t gen;{Guard g;if(!stageRequested)return;gen=stageGeneration;stageRequested=false;cacheBusy=true;stageLoading=true;candidate=staged;candidate.bank=1-activeBank;cacheDone=cacheTotal=0;cacheError=-1;cacheKitError=false;bool seen[128]{};for(unsigned i=0;i<candidate.data.length;i++){auto id=candidate.data.pattern[i];if(id<128&&!seen[id]){seen[id]=true;++cacheTotal;}}memset(seen,0,sizeof(seen));if(candidate.data.settings.kitMode)for(unsigned i=0;i<candidate.data.length;i++){auto id=candidate.data.settings.kitMode==1?candidate.data.settings.kit:candidate.data.settings.rowKit[i];if(!seen[id]){seen[id]=true;++cacheTotal;}}snprintf(status,sizeof(status),"LIVE PRELOAD 0/%u",cacheTotal);}
 auto &bank=cacheBanks[candidate.bank];auto &kb=kitBanks[candidate.bank];for(auto &e:bank){free(e.data);e.data=nullptr;e.slot=255;}unsigned np=0,nk=0;int failed=-1;bool kitFail=false;auto &d=candidate.data;
 for(unsigned i=0;i<d.length;i++){
  auto id=d.pattern[i];if(id<128){unsigned j=0;for(;j<np;j++)if(bank[j].slot==id)break;if(j==np){auto data=allocCache();if(!data||!ready||!readSlot(id,io,data?&data->multi:nullptr)){if(!data||!ready)fail(!ready?SdError::NoSD:SdError::Memory);free(data);failed=id;break;}data->p=io.p;data->adv=io.a;bank[j].slot=id;bank[j].data=data;++np;{Guard g;++cacheDone;}}candidate.rows[i]=bank[j].data;}
  if(d.settings.kitMode){id=d.settings.kitMode==1?d.settings.kit:d.settings.rowKit[i];unsigned j=0;for(;j<nk;j++)if(kb[j].slot==id)break;if(j==nk){if(!readSongKit(id,kb[j].data)){failed=id;kitFail=true;break;}kb[j].slot=id;++nk;{Guard g;++cacheDone;}}candidate.kits[i]=&kb[j].data;}
  {Guard g;snprintf(status,sizeof(status),"LIVE PRELOAD %u/%u",cacheDone,cacheTotal);}
#if defined(ARDUINO_ARCH_ESP32)
  vTaskDelay(1);
#endif
 }
 {Guard g;cacheBusy=false;stageLoading=false;if(gen!=stageGeneration){stageRequested=true;return;}if(failed>=0){cacheError=failed;cacheKitError=kitFail;snprintf(status,sizeof(status),"%c%03d FAILED - %s / old song retained",kitFail?'K':'P',failed,kitFail?"KIT ERROR":errorText());return;}staged=candidate;stageReady=true;snprintf(status,sizeof(status),"S%03u QUEUED",staged.target);}
}
// Called only with mux held; bounded pointer publication, no SD, free or allocation.
static void commitLiveSong(){
 bool wasRunning=seq.running,changedSync=seq.external!=staged.external;auto due=seq.due;auto pendingDue=seq.pendingDue;bool pending=seq.pending,first=seq.first;auto ticks=seq.ticks;
 seq.songOverride=255;seq.song=staged.data;seq.songMode=staged.enabled;activeBank=staged.bank;memcpy(seq.songCache,staged.rows,sizeof(seq.songCache));memcpy(kitRows,staged.kits,sizeof(kitRows));seq.songReady=true;seq.songCacheStale=false;cachePending=false;seq.songBlocked=false;if(!staged.preservePosition||!wasRunning){seq.songPos=seq.songRepeat=seq.songPart=0;seq.songEnded=false;seq.next=0;seq.firstBar=true;seq.resetTracks();seq.cancelRepeats();seq.variation=seq.songMode?seq.songVariation(0,0):seq.requestedVar;seq.current=255;}if(seq.songMode&&(seq.hasStoredPatterns()||seq.rec==3))seq.rec=0;
 if(changedSync)seq.setExternal(staged.external);else if(wasRunning){seq.due=due;seq.pendingDue=pendingDue;seq.pending=pending;seq.first=first;seq.ticks=ticks;}
 if(staged.load){perfMute=perfSolo=0;rollMask=0;rollRemaining=0;songSlot=staged.target;songStored=true;memcpy(songName,staged.name,24);songNameDirty=false;}else songNameDirty=true;
 stageReady=false;stageCommitted=true; // status text is refreshed on control/GUI; no formatting in audio hook
}
static bool liveBusy(){return stageRequested||stageReady||cacheBusy||songIo;}
void dtSongSwitchMode(){Guard g;if(!liveBusy())switchMode=(switchMode+1)%3;}
void dtSongView(DTSongView &v){portENTER_CRITICAL(&clockDisplayMux);uint16_t ext=clockDisplay.bpm((uint32_t)micros());portEXIT_CRITICAL(&clockDisplayMux);Guard g;v.song=seq.song;v.enabled=seq.songMode;v.running=seq.running;v.ended=seq.songEnded;v.pos=seq.songPos;v.repeat=seq.songRepeat;v.slot=songSlot;v.ready=seq.songReady;v.busy=cachePending||cacheBusy||songIo||stageRequested||stageReady;v.queued=stageReady;v.pendingEdit=!staged.load&&(stageRequested||stageLoading||stageReady);v.editSettings=v.pendingEdit?staged.data.settings:seq.song.settings;v.queueTarget=staged.target;v.switchMode=switchMode;v.queuedMode=staged.mode;v.external=seq.external;v.nameDirty=songNameDirty;v.done=cacheDone;v.total=cacheTotal;v.error=cacheError;v.kitError=cacheKitError;v.activeKit=seq.songKit(seq.songPos);v.activeBpm=seq.external?ext:seq.playTempo();v.activeSwing=seq.playSwing();v.activePattern=seq.song.pattern[seq.songPos]==255?slot:seq.song.pattern[seq.songPos];v.activeVar=seq.currentVar;memcpy(v.name,songName,24);}
void dtSongEdit(unsigned row,int op,int delta){Guard g;if(songIo||patternIo||seq.songBlocked||row>=16)return;
 bool live=seq.running,editingPending=stageRequested||stageReady||stageLoading;bool scalar=op==1||(op>=10&&op<=14);
 if(editingPending&&(!live||staged.load||scalar)){snprintf(status,sizeof(status),"LIVE EDIT QUEUED - wait for boundary");return;}
 if(live&&((cacheBusy&&!stageLoading)||!seq.songMode||op==0||op==6)){snprintf(status,sizeof(status),"LIVE EDIT BUSY / STOP for mode");return;}
 DTSong draft=editingPending?staged.data:seq.song;auto &s=live&&!scalar?draft:seq.song;switch(op){case 0:seq.songMode=!seq.songMode;if(seq.songMode&&!seq.songReady)if(!live)invalidateCache();break;case 1:s.loop^=1;break;case 2:s.length=(uint8_t)((s.length-1+16+delta)%16+1);if(!live)invalidateCache();break;case 3:s.var[row]=(s.var[row]+6+delta)%6;break;case 4:s.repeats[row]=(s.repeats[row]-1+16+delta)%16+1;break;case 5:{int n=s.pattern[row]==255?128:s.pattern[row];n=(n+129+delta)%129;s.pattern[row]=n==128?255:n;if(!live)invalidateCache();break;}case 6:if(!live)invalidateCache();break;
 case 7:s.settings.kitMode=(s.settings.kitMode+3+delta)%3;if(!live)invalidateCache();break;
 case 8:s.settings.kit=(s.settings.kit+128+delta)%128;if(!live)invalidateCache();break;
 case 9:s.settings.rowKit[row]=(s.settings.rowKit[row]+128+delta)%128;if(!live)invalidateCache();break;
 case 10:s.settings.tempoMode=(s.settings.tempoMode+3+delta)%3;break;
 case 11:{int n=s.settings.bpm()+delta;s.settings.setBpm(n<40?40:n>300?300:n);break;}
 case 12:{int n=s.settings.rowBpm(row)+delta;s.settings.setRowBpm(row,n<40?40:n>300?300:n);break;}
 case 13:s.settings.swingMode^=1;break;
 case 14:{int n=s.settings.swing+delta;s.settings.swing=n<0?0:n>45?45:n;break;}default:return;}if(live){if(!scalar){bool preserve=(!editingPending||staged.preservePosition)&&op>=7&&op<=9;staged=PendingSong{};staged.data=draft;staged.enabled=seq.songMode;staged.external=seq.external;staged.target=songSlot;staged.mode=1;staged.preservePosition=preserve;++stageGeneration;stageReady=false;stageRequested=true;snprintf(status,sizeof(status),"LIVE EDIT PRELOAD");}else{songNameDirty=true;snprintf(status,sizeof(status),"LIVE TEMPO / SWING / LOOP updated");}return;}seq.songPos=seq.songRepeat=seq.songPart=0;seq.songEnded=false;seq.next=0;seq.firstBar=true;seq.resetTracks();if(seq.songMode)seq.variation=seq.songVariation(0,0);else seq.variation=seq.requestedVar;if(seq.songMode&&(seq.hasStoredPatterns()||seq.rec==3))seq.rec=0;songNameDirty=true;}
void dtSongRequest(bool save,int target){Guard g;if(!liveBusy()&&!patternIo&&!seq.songBlocked&&target>=-1&&target<128){songIo=true;if(!seq.running)seq.songBlocked=true;songTarget=target<0?songSlot:target;songReq=save?2:1;snprintf(status,sizeof(status),"SONG %s requested",save?"SAVE":"LOAD");}else snprintf(status,sizeof(status),"SONG I/O BUSY - retry");}
void dtSeqKitChanged(){Guard g;if(stageReady){stageReady=false;stageRequested=true;}if(seq.hasSongKits()){if(seq.running)seq.songCacheStale=true;else invalidateCache();}}
void dtSeqService(){{Guard g;if(patternQueued&&!seq.running)commitPattern();if(patternCommitted){patternCommitted=false;snprintf(status,sizeof(status),"P%03u ACTIVE",slot);}if(patternQueued)return;if(stageReady&&!seq.running)commitLiveSong();if(stageCommitted){stageCommitted=false;snprintf(status,sizeof(status),"S%03u ACTIVE%s",songSlot,seq.running?"":" - PLAY / MIDI START");}}bool livePrep;{Guard g;livePrep=stageRequested;}if(livePrep){prepareLiveSong();return;}{Guard g;if(seq.songCacheStale&&!seq.running)invalidateCache();}int sr;uint8_t st;{Guard g;sr=songReq;st=songTarget;songReq=0;}if(sr){songStorage(sr,st);return;}bool prep;{Guard g;prep=cachePending&&!seq.running&&!req;}if(prep){prepareSong();return;}int op,pv;uint8_t s;{Guard g;op=req;s=reqSlot;req=0;pv=preview;preview=-1;}if(op){sdError=ready?SdError::Busy:SdError::NoSD;bool ok=false;uint32_t rev=0;if(op==1){ok=ready&&readSlot(s,io,ioLocks);if(ok){Guard g;if(patternLiveLoad&&seq.running){queuedPattern=s;patternQueued=true;snprintf(status,sizeof(status),"P%03u QUEUED - next variation",s);return;}installPattern();slot=s;}}else if(op==2){ok=ready&&snapshotPattern(rev)&&save(s,io);if(ok){Guard g;slot=s;seq.clean=rev;if(!seq.songMode||!seq.running){for(auto &e:cacheBanks[activeBank])if(e.data&&e.slot==s){e.slot=254;invalidateCache();}}}}{Guard g;seq.songBlocked=false;patternIo=false;patternLiveLoad=false;}result(op==1?"LOAD":"SAVE",s,ok);return;}if(pv>=0){{Guard g;if(seq.running&&seq.songMode)return;}sdError=SdError::NoSD;bool ok=ready&&readSlot((uint8_t)pv,io,ioLocks);Guard g;snprintf(status,sizeof(status),"P%03d %s%s",pv,ok?io.p.name:errorText(),ok&&recoveredBackup?" [BAK]":"");return;}serviceSongPreview();}
void dtSeqRequest(int op,uint8_t s){if(s>127||op<1||op>2)return;Guard g;if(!patternIo&&!req&&!liveBusy()&&!seq.songBlocked&&!(seq.running&&seq.songMode)){patternIo=true;patternLiveLoad=op==1&&seq.running;if(!seq.running)seq.songBlocked=true;req=op;reqSlot=s;preview=-1;snprintf(status,sizeof(status),"%s requested",patternLiveLoad?"LIVE PRELOAD":op==1?"LOAD":"SAVE");}else snprintf(status,sizeof(status),"PATTERN I/O BUSY / SONG active");}
void dtSeqCancelPattern(){Guard g;if(patternQueued){patternQueued=false;patternIo=false;patternLiveLoad=false;snprintf(status,sizeof(status),"P%03u QUEUE CANCELLED",queuedPattern);}}
void dtSeqPreview(uint8_t s){Guard g;if(!patternIo)preview=s;}
void dtSeqStorageStatus(char *out,size_t n){if(!n)return;Guard g;strncpy(out,status,n-1);out[n-1]=0;}
void dtSeqAudio(uint8_t *out,DTStepHit *locks,bool *running,DTKitPayload *kit,bool *kitActive){Guard g;if(patternQueued&&seq.running&&!seq.songMode&&seq.next==0&&(!seq.external?seq.frame>=seq.due:seq.pending&&seq.frame>=seq.pendingDue))commitPattern();if(stageReady){bool stepDue=seq.running&&(!seq.external?seq.frame>=seq.due:seq.pending&&seq.frame>=seq.pendingDue);bool boundary=stepDue&&seq.next==0;bool endSong=boundary&&(!seq.songMode||(!seq.firstBar&&seq.songPos+1==seq.song.length&&seq.songRepeat+1==seq.song.repeats[seq.songPos]&&seq.songPart+1==seq.songParts(seq.songPos)));if(!seq.running||(staged.mode==0&&stepDue)||(staged.mode==1&&boundary)||(staged.mode==2&&endSong))commitLiveSong();}const auto oldHits=seq.hits;seq.quantum(out,locks);
 // Roll subdivisions are anchored to actual sequencer steps, never a free-running
 // clock. Existing programmed hits/locks take priority when they coincide.
 if(!seq.running){rollMask=0;rollRemaining=0;}
 else if(rollMask){
  if(seq.hits!=oldHits){unsigned n=1u<<rollRate;rollRemaining=n;rollAt=seq.lastOn;rollSpacing=seq.lastPeriod*(100+(seq.current&1?-(int)seq.playSwing():(int)seq.playSwing()))/100/n;}
  if(rollRemaining&&seq.frame>=rollAt+(16ULL<<16)){
   auto &p=seq.playPattern();for(unsigned t=0;t<10;t++)if((rollMask&(1u<<t))&&!out[t]&&!(p.mute&(1u<<t))&&(!p.solo||(p.solo&(1u<<t)))){out[t]=110;if(locks)locks[t]=DTStepHit{};}
   --rollRemaining;rollAt+=rollSpacing;
  }
 }else rollRemaining=0;
 if(seq.running&&seq.songMode){for(unsigned t=0;t<10;t++)if((perfMute&(1<<t))||(perfSolo&&!(perfSolo&(1<<t))))out[t]=0;}else if(!seq.running){perfMute=perfSolo=0;}if(running)*running=seq.running;bool active=seq.running&&seq.songMode&&seq.hasSongKits()&&seq.songReady&&kitRows[seq.songPos];if(kitActive)*kitActive=active;if(active&&kit){for(unsigned t=0;t<10;t++)if(out[t]){*kit=*kitRows[seq.songPos];break;}}}
void dtSeqRealtime(uint8_t b,uint32_t us){Guard g;if((stageRequested||stageReady||songIo||cacheBusy)&&!seq.running&&(b==0xFA||b==0xFB))return;if(patternIo&&!seq.running&&(b==0xFA||b==0xFB))return;seq.clock(b,us);if(b==0xFC&&seq.external){rollMask=0;rollRemaining=0;}}
void dtSeqRecord(uint8_t t,uint8_t vel){Guard g;seq.record(t,vel);}
void dtSeqClockDisplayTick(uint32_t us){portENTER_CRITICAL(&clockDisplayMux);clockDisplay.tick(us);portEXIT_CRITICAL(&clockDisplayMux);}
void dtSeqView(uint8_t t,uint8_t page,DTSeqView &v){
 // Separate lock: display filtering never runs under the audio sequencer lock.
 portENTER_CRITICAL(&clockDisplayMux);const uint16_t extBpm=clockDisplay.bpm((uint32_t)micros());portEXIT_CRITICAL(&clockDisplayMux);
 Guard g;v.externalBpm=seq.external?extBpm:0;v.patternQueued=patternQueued;v.patternLoading=patternLiveLoad&&!patternQueued;v.queuedPattern=queuedPattern;v.rollMask=rollMask;v.rollRate=rollRate;v.songOverride=seq.songOverride;uint8_t a=seq.requestedVar;memcpy(v.name,seq.p.name,24);v.revision=seq.revision;v.tempo=seq.p.tempo;v.mute=seq.running&&seq.songMode?perfMute:seq.p.mute;v.solo=seq.running&&seq.songMode?perfSolo:seq.p.solo;v.length=seq.p.length[a];t%=10;v.trackLength=seq.trackLen(a,t);v.trackOverride=seq.adv.trackLength[a][t];v.direction=seq.adv.direction[a][t];v.chain=seq.adv.chain;v.extra=seq.adv.step[a][t][seq.cursor%64];v.selectedCell=seq.p.cell[a][t][seq.cursor%64];v.multiReady=seq.multi!=nullptr;memset(v.locks,0,24);if(seq.multi)memcpy(v.locks,seq.multi->step[a][t][seq.cursor%64],24);if(v.extra.lockParam&&!v.locks[v.extra.lockParam-1])v.locks[v.extra.lockParam-1]=v.extra.lockValue+1;v.lockCount=0;for(auto x:v.locks)if(x)v.lockCount++;
 // Page indicators: inspect only the visible 16 steps, not the full pattern.
 for(unsigned i=0;i<16;i++){unsigned st=(page%4)*16+i;v.lockFlags[i]=seq.adv.step[a][t][st].lockParam!=0;if(!v.lockFlags[i]&&seq.multi)for(auto x:seq.multi->step[a][t][st])if(x){v.lockFlags[i]=1;break;}}v.swing=seq.p.swing;v.var=a;v.activeVar=seq.currentVar;v.step=seq.running?seq.trackCurrent[t]:255;v.cursor=seq.cursor;v.rec=seq.rec;v.slot=slot;v.activeSlot=seq.songMode&&seq.song.pattern[seq.songPos]!=255?seq.song.pattern[seq.songPos]:slot;v.cachedPlayback=seq.running&&seq.songMode&&seq.song.pattern[seq.songPos]!=255;v.songMode=seq.songMode;v.songReady=seq.songReady&&!seq.songBlocked;v.activeTempo=seq.playTempo();v.activeSwing=seq.playSwing();v.running=seq.running;v.external=seq.external;v.dirty=seq.revision!=seq.clean;memcpy(v.cell,seq.p.cell[a][t%10]+(page%4)*16,16);}
void dtSeqPlay(){Guard g;if(seq.running){seq.stop();perfMute=perfSolo=0;rollMask=0;rollRemaining=0;}else if(patternIo||seq.songBlocked||stageRequested||stageReady||songIo||cacheBusy)return;else if(seq.songMode&&(!seq.songReady||seq.songCacheStale)){if(!cachePending&&!cacheBusy)invalidateCache();}else seq.start(true);}
void dtSeqStop(){Guard g;seq.stop();perfMute=perfSolo=0;rollMask=0;rollRemaining=0;}
void dtSeqRollToggle(uint8_t t){Guard g;if(t<10&&seq.running){rollMask^=1u<<t;if(!rollMask)rollRemaining=0;}}
void dtSeqRollRate(){Guard g;rollRate=(rollRate+1)%3;rollRemaining=0;}
void dtSeqRollClear(){Guard g;rollMask=0;rollRemaining=0;}
void dtSeqSync(){Guard g;if(liveBusy()||patternIo)return;rollMask=0;rollRemaining=0;seq.setExternal(!seq.external);songNameDirty=true;}
void dtSeqVar(uint8_t v){Guard g;seq.setVariation(v);}
void dtSeqLength(){Guard g;auto v=seq.requestedVar;auto n=seq.p.length[v];seq.setLength(v,n==16?32:n==32?64:16);}
void dtSeqTempo(int d){Guard g;if(seq.external)return;int n=seq.p.tempo+d;if(n<40)n=40;if(n>300)n=300;if(n!=seq.p.tempo){seq.p.tempo=n;seq.edit();}}
void dtSeqSwing(int d){Guard g;int n=seq.p.swing+d;if(n<0)n=0;if(n>45)n=45;if(n!=seq.p.swing){seq.p.swing=n;seq.edit();}}
void dtSeqRec(){Guard g;if(seq.songMode&&seq.hasStoredPatterns()){seq.rec=0;return;}seq.rec=(seq.rec+1)%4;if(seq.rec==3&&seq.songMode)seq.rec=0;}
void dtSeqCursor(uint8_t s){Guard g;if(s<64)seq.cursor=s;}
void dtSeqToggle(uint8_t t,uint8_t s){Guard g;auto a=seq.requestedVar;if(t<10&&s<seq.trackLen(a,t))seq.setCell(a,t,s,seq.p.cell[a][t][s]?0:100);}
void dtSeqVelocity(uint8_t t,uint8_t s,int d){Guard g;auto a=seq.requestedVar;if(t>=10||s>=seq.trackLen(a,t))return;uint8_t old=seq.p.cell[a][t][s];int n=(old&127)+d;if(!old)n=100;if(n<1)n=1;if(n>127)n=127;seq.setCell(a,t,s,(old&128)|n);}
void dtSeqAccent(uint8_t t,uint8_t s){Guard g;auto a=seq.requestedVar;if(t<10&&s<seq.trackLen(a,t)){uint8_t x=seq.p.cell[a][t][s];if(x)seq.setCell(a,t,s,x^128);}}
void dtSeqMute(uint8_t t){if(t<10){Guard g;if(seq.running&&seq.songMode)perfMute^=1<<t;else{seq.p.mute^=1<<t;seq.edit();}}}
void dtSeqSolo(uint8_t t){if(t<10){Guard g;if(seq.running&&seq.songMode)perfSolo^=1<<t;else{seq.p.solo^=1<<t;seq.edit();}}}
void dtSeqCopy(){Guard g;uint8_t a=seq.requestedVar,b=(a+1)%4;memcpy(seq.p.cell[b],seq.p.cell[a],640);seq.p.length[b]=seq.p.length[a];memcpy(seq.adv.step[b],seq.adv.step[a],sizeof(seq.adv.step[b]));memcpy(seq.adv.trackLength[b],seq.adv.trackLength[a],10);memcpy(seq.adv.direction[b],seq.adv.direction[a],10);if(seq.multi)memcpy(seq.multi->step[b],seq.multi->step[a],sizeof(seq.multi->step[b]));seq.edit();}
void dtSeqClear(){Guard g;memset(seq.p.cell[seq.requestedVar],0,640);memset(seq.adv.step[seq.requestedVar],0,sizeof(seq.adv.step[0]));if(seq.multi)memset(seq.multi->step[seq.requestedVar],0,sizeof(seq.multi->step[0]));seq.edit();}
void dtSeqRename(const char *name){if(!name||!name[0])return;Guard g;memset(seq.p.name,0,24);strncpy(seq.p.name,name,23);seq.edit();}

static int clampAdv(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
void dtSeqAdvancedEdit(uint8_t t,uint8_t s,DTAdvAction op,int d){
 if(t>=10||s>=64)return;Guard g;uint8_t a=seq.requestedVar;auto &e=seq.adv.step[a][t][s];
 auto &len=seq.adv.trackLength[a][t];auto &dir=seq.adv.direction[a][t];
 if(op==ADV_TRACK_LENGTH){len=d==-64?0:clampAdv((int)seq.trackLen(a,t)+d,1,64);if(seq.cursor>=seq.trackLen(a,t))seq.cursor=0;}
 else if(op==ADV_DIRECTION)dir=(dir+1)%4;
 else if(op==ADV_CHAIN)seq.adv.chain=seq.adv.chain==0?3:seq.adv.chain==3?15:0;
 else if(op==ADV_COPY_TRACK){uint8_t b=(t+1)%10;memcpy(seq.p.cell[a][b],seq.p.cell[a][t],64);memcpy(seq.adv.step[a][b],seq.adv.step[a][t],sizeof(seq.adv.step[a][t]));seq.adv.trackLength[a][b]=len;seq.adv.direction[a][b]=dir;if(seq.multi)memcpy(seq.multi->step[a][b],seq.multi->step[a][t],sizeof(seq.multi->step[a][b]));}
 else if(op==ADV_CLEAR_TRACK){memset(seq.p.cell[a][t],0,64);memset(seq.adv.step[a][t],0,sizeof(seq.adv.step[a][t]));if(seq.multi)memset(seq.multi->step[a][t],0,sizeof(seq.multi->step[a][t]));}
 else if(op==ADV_RANDOM_TRACK){for(unsigned i=0;i<seq.trackLen(a,t);i++){seq.p.cell[a][t][i]=(seq.random()%100<(i%4==0?65:25))?70+seq.random()%48:0;seq.adv.step[a][t][i]={};if(seq.multi)memset(seq.multi->step[a][t][i],0,24);}}
 else {if(s>=seq.trackLen(a,t))return;switch(op){
 case ADV_PROB:{int n=clampAdv(e.chance()+d,0,100);e.probability=n==100?0:n+1;break;}
 case ADV_RATCHET:e.timing=(e.timing&248)|(clampAdv(e.ratchet()+d,1,8)-1);break;
 case ADV_DELAY:e.timing=(e.timing&7)|(clampAdv(e.delay()+d,0,25)<<3);break;
 case ADV_LOCK_PARAM:e.lockParam=clampAdv(e.lockParam+d,0,24);break;
 case ADV_LOCK_VALUE:e.lockValue=clampAdv(e.lockValue+d,0,127);break;
 case ADV_COPY_STEP:{uint8_t b=(s+1)%seq.trackLen(a,t);seq.p.cell[a][t][b]=seq.p.cell[a][t][s];seq.adv.step[a][t][b]=e;if(seq.multi&&b!=s)memcpy(seq.multi->step[a][t][b],seq.multi->step[a][t][s],24);break;}
 default:return;}}
 seq.edit();
}

void dtSeqSetLock(uint8_t t,uint8_t s,uint8_t param,int value){
 if(t>=10||s>=64||param>=24||value< -1||value>127)return;Guard g;uint8_t a=seq.requestedVar;if(!seq.multi||s>=seq.trackLen(a,t))return;
 auto &e=seq.adv.step[a][t][s];auto &x=seq.multi->step[a][t][s][param];uint8_t n=value+1;
 if(e.lockParam==param+1){e.lockParam=e.lockValue=0;x=n;seq.edit();}else if(x!=n){x=n;seq.edit();}
}
void dtSeqClearLocks(uint8_t t,uint8_t s){if(t>=10||s>=64)return;Guard g;uint8_t a=seq.requestedVar;if(s>=seq.trackLen(a,t))return;auto &e=seq.adv.step[a][t][s];bool changed=e.lockParam!=0;e.lockParam=e.lockValue=0;if(seq.multi){auto &l=seq.multi->step[a][t][s];for(auto &x:l){changed|=x!=0;x=0;}}if(changed)seq.edit();}

bool dtSeqTrackLockCounts(uint8_t t,bool allVariations,uint16_t counts[24]){
 if(!counts)return false;memset(counts,0,24*sizeof(*counts));if(t>=10)return false;
 Guard g;unsigned first=allVariations?0:seq.requestedVar,last=allVariations?4:first+1;
 for(unsigned a=first;a<last;a++)for(unsigned s=0;s<64;s++){
  const auto &e=seq.adv.step[a][t][s];
  for(unsigned k=0;k<24;k++)if(e.lockParam==k+1||(seq.multi&&seq.multi->step[a][t][s][k]))++counts[k];
 }
 return true;
}
bool dtSeqClearTrackLocks(uint8_t t,bool allVariations,int param){
 if(t>=10||param< -1||param>=24)return false;
 Guard g;if(seq.running||seq.rec!=0||patternIo||seq.songBlocked||liveBusy())return false;
 unsigned first=allVariations?0:seq.requestedVar,last=allVariations?4:first+1;bool changed=false;
 for(unsigned a=first;a<last;a++)for(unsigned s=0;s<64;s++){
  auto &e=seq.adv.step[a][t][s];
  if(e.lockParam&&(param<0||e.lockParam==param+1)){e.lockParam=e.lockValue=0;changed=true;}
  if(seq.multi){auto &l=seq.multi->step[a][t][s];
   if(param<0){for(auto &x:l)if(x){x=0;changed=true;}}
   else if(l[param]){l[param]=0;changed=true;}
  }
 }
 if(changed)seq.edit();return true;
}

void dtSeqTransportView(bool &running,bool &external,uint16_t &tempo){Guard g;running=seq.running;external=seq.external;tempo=seq.playTempo();}
bool dtSeqRecordAutomation(uint8_t t,uint8_t param,uint8_t value){Guard g;return seq.recordAutomation(t,param,value);}
bool dtSeqAutomationArmed(){Guard g;return seq.rec==3;}
void dtSeqStartInternal(){Guard g;if(!seq.external&&!seq.running&&!patternIo&&!seq.songBlocked&&!stageRequested&&!stageReady&&!songIo&&!cacheBusy)seq.start(true);}

void dtSeqPerformanceVar(uint8_t v){Guard g;if(v>3)return;if(seq.songMode){if(seq.running)seq.songOverride=v;}else seq.setVariation(v);}
void dtSeqRecallView(uint8_t &pattern,uint8_t &song,bool &songMode,bool &external){Guard g;pattern=slot;song=songStored?songSlot:255;songMode=seq.songMode;external=seq.external;}
void dtSeqRestoreRecall(bool songMode,bool external){Guard g;if(seq.running)return;seq.setExternal(external);seq.songMode=songMode&&songStored;seq.songPos=seq.songRepeat=seq.songPart=0;seq.next=0;seq.firstBar=true;seq.resetTracks();seq.variation=seq.songMode?seq.songVariation(0,0):seq.requestedVar;}

bool dtSeqAutomationReady(){Guard g;return seq.rec==3&&seq.running&&!seq.songMode&&seq.current!=255&&seq.multi;}
