#include <cstdio>
#include <cassert>
#include <filesystem>
#include <cstring>
#include <SD.h>
uint32_t mockMicros=0; FakeSD SD{};
struct SerialStub {template<class... T> void printf(const char*,T...){} void println(const char*){}} Serial;
#include "DT_KitStore.cpp"
#define DRUM_NCH 10u
#include "kits.c"
namespace Board{bool sdReady(){return true;}}
static DTKitPayload applied{};
bool dtKitAudioApply(const DTKitPayload &p){applied=p;return true;}
bool dtKitAudioSnapshot(DTKitPayload &p){p=applied;return true;}
bool dtKitInternalPayload(uint8_t slot,DTKitPayload &p){if(slot>=3)return false;p={};memcpy(p.name,DRUM_KITS[slot].name,8);for(int i=0;i<10;i++)memcpy(p.params[i],DRUM_KITS[slot].pat[i].p,24);p.master=127;return true;}
bool dtKitAudioDirty(){return false;}
void dtKitAudioMarkSaved(){}
void dtSeqKitChanged(){}
static void requestLoad(int n){dtKitRequestLoad(n);dtKitStoreService();}
static void requestSave(int n){dtKitRequestSave(n);dtKitStoreService();}
static void rawWrite(const char *file,const DTKitPayload &p){SD.remove(file);File f=SD.open(file,FILE_WRITE);assert(f);Header h{MAGIC,VERSION,sizeof(Header),sizeof(p),crc32((const uint8_t*)&p,sizeof(p))};assert(f.write((const uint8_t*)&h,sizeof(h))==sizeof(h));assert(f.write((const uint8_t*)&p,sizeof(p))==sizeof(p));f.close();}
int main(int argc,char **argv){assert(argc==3);SD.root=argv[1];dtKitStoreBegin();
 for(int i=0;i<128;i++){requestLoad(i);assert(dtKitLastResult()==1&&dtKitCurrentSlot()==i&&dtKitPayloadValid(applied));if(i<3){DTKitPayload q;assert(dtKitInternalPayload(i,q));assert(!memcmp(&q,&applied,sizeof(q)));}}
 puts("PASS: 128 published RTD kits loaded; K000-K002 match internal tables");
 SD.root=argv[2];dtKitStoreBegin();
 for(int i=0;i<3;i++){requestLoad(i);assert(dtKitLastResult()==1&&dtKitInternalFallback()&&dtKitCurrentSlot()==i);}
 const char *m="/RTAL_DRUMTRONIQUE/KITS/K126.rtd",*bk="/RTAL_DRUMTRONIQUE/KITS/K126.bak",*tmp="/RTAL_DRUMTRONIQUE/KITS/K126.tmp";
 DTKitPayload valid{};strcpy(valid.name,"VALID");valid.master=127;valid.params[0][20]=100;
 DTKitPayload bad=valid;bad.params[0][20]=255;rawWrite(m,bad);auto prev=applied;requestLoad(126);assert(dtKitLastResult()==-1&&!memcmp(&prev,&applied,sizeof(prev)));
 bad=valid;bad.master=255;rawWrite(m,bad);requestLoad(126);assert(dtKitLastResult()==-1&&!memcmp(&prev,&applied,sizeof(prev)));assert(!writePath(tmp,bad));
 assert(writePath(bk,valid));requestLoad(126);assert(dtKitLastResult()==1&&!memcmp(&valid,&applied,sizeof(valid)));
 applied.params[0][20]=110;mockRenameFailFrom=tmp;requestSave(126);DTKitPayload got{};assert(dtKitLastResult()==-1&&readPath(bk,got)&&!memcmp(&valid,&got,sizeof(valid)));assert(readPath(tmp,got)&&got.params[0][20]==110);requestLoad(126);assert(dtKitLastResult()==1&&applied.params[0][20]==100);
 puts("PASS: CRC-valid illegal patch/master values rejected; corrupt primary cannot replace good backup on failed publish");
 requestSave(126);assert(dtKitLastResult()==1&&readPath(m,got));applied.params[0][20]=120;mockRenameFailFrom=tmp;requestSave(126);assert(dtKitLastResult()==-1&&readPath(bk,got)&&got.params[0][20]==100);
 requestLoad(126);assert(dtKitLastResult()==1&&applied.params[0][20]==100);requestSave(126);assert(dtKitLastResult()==1&&readPath(m,got));
 mockWriteFail=1;requestSave(126);assert(dtKitLastResult()==-1&&readPath(m,got));
 mockRenameFailFrom=m;requestSave(126);assert(dtKitLastResult()==-1&&readPath(m,got));
 puts("PASS: write failure, primary rotation failure, final rename failure and retry preserve loadable data");
}
