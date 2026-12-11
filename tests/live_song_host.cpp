#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
#include <filesystem>
uint32_t mockMicros=0; FakeSD SD{};namespace Board{bool sdReady(){return true;}}
uint32_t crc(const void *ptr,size_t n){uint32_t c=~0u;auto b=(const uint8_t*)ptr;while(n--){c^=*b++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u&(0u-(c&1)));}return ~c;}
void fixtureKit(unsigned id,unsigned val,const char *ext="rtd"){DTKitPayload k{};strcpy(k.name,"TEST KIT");for(auto &r:k.params)memset(r,val,24);k.master=100;uint32_t h[]={0x4B544452,0x100001,sizeof(k),crc(&k,sizeof(k))};char path[80];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/KITS/K%03u.%s",id,ext);FILE*f=fopen(SD.path(path).c_str(),"wb");assert(f);fwrite(h,1,16,f);fwrite(&k,1,sizeof(k),f);fclose(f);}
void fixturePattern(unsigned id,unsigned bpm){DTPattern p{};strcpy(p.name,"TEMPO FIXTURE");p.tempo=bpm;p.swing=id?30:10;for(unsigned v=0;v<4;v++){p.length[v]=16;for(unsigned i=0;i<16;i++)p.cell[v][id][i]=100;}uint32_t h[]={0x50544452,0x100001,sizeof(p),crc(&p,sizeof(p))};char path[80];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/PATTERNS/P%03u.rtp",id);FILE*f=fopen(SD.path(path).c_str(),"wb");assert(f);fwrite(h,1,16,f);fwrite(&p,1,sizeof(p),f);fclose(f);}
int main(int argc,char**argv){assert(argc==2);SD.root=argv[1];SD.mkdir("/RTAL_DRUMTRONIQUE/KITS");fixtureKit(0,30);fixtureKit(1,90);fixturePattern(0,100);fixturePattern(1,200);dtSeqBegin();DTSongView v{};auto view=[&](){dtSongView(v);};uint8_t h[10];DTKitPayload k{};bool run=false,active=false;auto q=[&](){dtSeqAudio(h,nullptr,&run,&k,&active);};auto load=[&](int n){dtSongRequest(false,n);dtSeqService();dtSeqService();view();};auto save=[&](int n){dtSongRequest(true,n);dtSeqService();};
 dtSongEdit(0,2,-2);dtSongEdit(0,5,1);dtSongEdit(1,5,2);dtSongEdit(0,0);dtSeqService();save(90); // INT, P0 then P1, K0
 dtSongEdit(0,5,1);dtSongEdit(0,8,1);dtSongEdit(0,11,100);dtSeqService();save(91); // INT P1, K1
 dtSeqSync();save(92);dtSeqSync(); // EXT song
 dtSongEdit(0,8,1);save(93); // missing K2, valid song metadata
 load(90);assert(v.ready&&!v.external);dtSeqPlay();q();assert(run&&h[0]&&active&&k.params[0][0]==30);
 dtSongEdit(0,11,20);dtSongEdit(0,14,5);view();assert(v.running&&v.activeBpm==120&&v.activeSwing==15&&v.pos==0);
 dtSeqMute(0);for(int i=0;i<500;i++){q();assert(!h[0]);}dtSeqMute(0);
 dtSongEdit(0,8,2);dtSongEdit(0,8,-1);view();assert(v.pendingEdit&&v.editSettings.kit==1&&v.song.settings.kit==0);dtSeqService();view();assert(v.queued&&v.running&&v.slot==90);dtSongEdit(0,8,1);dtSongEdit(0,8,-1);dtSeqService();view();assert(v.queued&&v.editSettings.kit==1);unsigned opens=SD.opens;for(int i=0;i<30000;i++){q();view();if(!v.queued&&h[1])break;}assert(run&&v.pos==1&&h[1]&&k.params[1][0]==90&&SD.opens==opens);puts("PASS: live BPM/swing, performance mute, kit preload + boundary switch preserving song position");
 load(91);assert(v.queued&&v.slot==90&&v.running);opens=SD.opens;for(int i=0;i<30000&&v.queued;i++){q();view();}assert(v.slot==91&&run&&v.pos==0&&h[1]&&k.params[1][0]==90&&SD.opens==opens);puts("PASS: live song load switches actual pattern/kit at variation boundary, no SD opens in audio");
 load(93);assert(!v.queued&&v.slot==91&&v.running&&v.error==2&&v.kitError);load(94);assert(v.slot==91&&v.running);puts("PASS: missing song/kit keeps active playback");
 dtSongSwitchMode(); // next song
 load(90);assert(v.queued&&v.queuedMode==2);for(int i=0;i<50000&&v.queued;i++){q();view();}assert(v.slot==90&&run&&v.pos==0&&h[0]);
 dtSongSwitchMode(); // next step
 load(91);assert(v.queued&&v.queuedMode==0);for(int i=0;i<5000&&v.queued;i++){q();view();}assert(v.slot==91&&run&&h[1]);puts("PASS: NEXT SONG and NEXT STEP queue modes");
 load(92);for(int i=0;i<5000&&v.queued;i++){q();view();}assert(v.slot==92&&!v.running&&v.external);dtSeqRealtime(0xFA,10000);dtSeqRealtime(0xF8,20000);q();assert(run&&h[1]);
 // Same EXT mode: live load of its own saved copy preserves clock and starts on next step.
 save(95);load(95);assert(v.queued&&v.running&&v.external);uint32_t us=20000;for(int i=0;i<20&&v.queued;i++){us+=20833;dtSeqRealtime(0xF8,us);for(int j=0;j<58;j++)q();view();}assert(v.slot==95&&v.running&&v.external&&!v.queued);dtSeqRealtime(0xFC,us+1);load(90);assert(!v.external&&!v.running);load(92);assert(v.external&&!v.running);puts("PASS: V5 INT/EXT persistence, explicit new start on clock source change, same-EXT live switch");
 // Genuine V4 (truncate V5 and recompute CRC): old files preserve current sync.
 auto path=SD.path("/RTAL_DRUMTRONIQUE/SONGS/S090.rts");FILE*f=fopen(path.c_str(),"rb");assert(f);uint32_t header[4];uint8_t old[130];assert(fread(header,1,16,f)==16&&fread(old,1,130,f)==130);fclose(f);header[1]=0x100004;header[2]=130;header[3]=crc(old,130);f=fopen(SD.path("/RTAL_DRUMTRONIQUE/SONGS/S096.rts").c_str(),"wb");assert(f);fwrite(header,1,16,f);fwrite(old,1,130,f);fclose(f);load(96);assert(v.external&&!v.running&&v.ready);puts("PASS: genuine V4 migration preserves current clock source");
}
