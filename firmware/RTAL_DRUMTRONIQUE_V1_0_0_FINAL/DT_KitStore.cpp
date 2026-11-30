#include "DT_KitStore.h"
#include "DT_Seq.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <string.h>
#include <stdlib.h>
#include "PINS_JC4827W543.h"
#include "Board.h"
namespace {
constexpr uint32_t MAGIC=0x4B544452; // RTDK little-endian
constexpr uint16_t VERSION=1;
constexpr char ROOT[]="/RTAL_DRUMTRONIQUE";
constexpr char DIR[]="/RTAL_DRUMTRONIQUE/KITS";
struct __attribute__((packed)) Header {uint32_t magic;uint16_t version;uint16_t headerSize;uint32_t payloadSize;uint32_t crc;};
static bool ready=false;
static bool nameDirty=false;
static char currentName[24]="CLASSIC";
static volatile uint32_t currentRevision=1;
static char requestedRename[24]="";
static volatile bool renamePending=false;
static volatile int pending=-1;
static volatile int pendingSave=-1;
static volatile uint32_t resultRevision=0;
static volatile int lastResult=0;
static uint8_t currentSlot=0;
static bool internalFallback=true;
static volatile int lastOperationSlot=-1;
static volatile int lastOperationType=0;
static volatile int pendingName=-1;
static volatile uint32_t nameRevision=0;
static uint8_t nameSlot=0;
static bool nameValid=false;
static char previewName[24]="";
uint32_t crc32(const uint8_t *p,size_t n) {
 uint32_t c=0xFFFFFFFFu;
 for(size_t i=0;i<n;i++){c^=p[i];for(uint8_t b=0;b<8;b++)c=(c>>1)^(0xEDB88320u & (uint32_t)-(int32_t)(c&1u));}
 return ~c;
}
void path(uint8_t slot,const char *ext,char *out,size_t size){snprintf(out,size,"%s/K%03u.%s",DIR,(unsigned)slot,ext);}
bool readPath(const char *filename,DTKitPayload &p){
 File f=SD.open(filename,FILE_READ);if(!f)return false;
 Header h{};bool ok=f.size()==(size_t)(sizeof(h)+sizeof(p)) && f.read((uint8_t*)&h,sizeof(h))==sizeof(h);
 if(ok)ok=h.magic==MAGIC&&h.version==VERSION&&h.headerSize==sizeof(h)&&h.payloadSize==sizeof(p);
 if(ok)ok=f.read((uint8_t*)&p,sizeof(p))==sizeof(p);
 f.close();if(!ok)return false;
 if(crc32((const uint8_t*)&p,sizeof(p))!=h.crc)return false;
 p.name[sizeof(p.name)-1]=0;return true;
}
bool writePath(const char *filename,const DTKitPayload &p){
 SD.remove(filename);File f=SD.open(filename,FILE_WRITE);if(!f)return false;
 Header h{MAGIC,VERSION,(uint16_t)sizeof(Header),(uint32_t)sizeof(p),crc32((const uint8_t*)&p,sizeof(p))};
 bool ok=f.write((const uint8_t*)&h,sizeof(h))==sizeof(h);
 if(ok)ok=f.write((const uint8_t*)&p,sizeof(p))==sizeof(p);
 f.flush();f.close();return ok;
}
// Prefer SD main/backup. Only use internal K000-K002 if neither file exists
// (or SD is unavailable); never hide corruption of an existing SD file.
bool resolveKit(uint8_t slot,DTKitPayload &p,bool &internal){
 internal=false;
 if(slot>127)return false;
 char mainPath[64],bak[64];path(slot,"rtd",mainPath,sizeof(mainPath));path(slot,"bak",bak,sizeof(bak));
 if(ready){
  const bool mainExists=SD.exists(mainPath),bakExists=SD.exists(bak);
  if(mainExists&&readPath(mainPath,p))return true;
  if(bakExists&&readPath(bak,p))return true;
  if(mainExists||bakExists)return false;
 }
 internal=dtKitInternalPayload(slot,p);return internal;
}
bool load(uint8_t slot){
 DTKitPayload p{};bool internal=false;
 if(!resolveKit(slot,p,internal)||!dtKitAudioApply(p))return false;
 memcpy(currentName,p.name,sizeof(currentName));currentName[23]=0;currentSlot=slot;internalFallback=internal;__atomic_store_n(&nameDirty,false,__ATOMIC_RELAXED);currentRevision++;
 return true;
}
bool save(uint8_t slot){
 if(!ready||slot>127)return false;
 DTKitPayload p{};if(!dtKitAudioSnapshot(p))return false;
 memcpy(p.name,currentName,sizeof(p.name));
 char mainPath[64],tmp[64],bak[64];path(slot,"rtd",mainPath,sizeof(mainPath));path(slot,"tmp",tmp,sizeof(tmp));path(slot,"bak",bak,sizeof(bak));
 if(!writePath(tmp,p))return false;
 DTKitPayload verify{};if(!readPath(tmp,verify)){SD.remove(tmp);return false;}
 // Keep the original until the new file has been fully written and verified.
 if(SD.exists(mainPath)){
   if(SD.exists(bak))SD.remove(bak);
   if(!SD.rename(mainPath,bak))return false;
 }
 if(!SD.rename(tmp,mainPath)){
   if(SD.exists(bak)&&!SD.exists(mainPath))SD.rename(bak,mainPath);
   return false;
 }
 dtSeqKitChanged();dtKitAudioMarkSaved();__atomic_store_n(&nameDirty,false,__ATOMIC_RELAXED);currentSlot=slot;internalFallback=false;currentRevision++;return true;
}
}
void dtKitRequestRename(const char *name){
 if(!name)return;
 strncpy(requestedRename,name,sizeof(requestedRename)-1);requestedRename[23]=0;renamePending=true;
}
bool dtKitDirty(){return dtKitAudioDirty() || __atomic_load_n(&nameDirty,__ATOMIC_RELAXED);}
uint32_t dtKitCurrentRevision(){return currentRevision;}
bool dtKitInternalFallback(){return internalFallback;}
int dtKitLastOperationSlot(){return lastOperationSlot;}
int dtKitLastOperationType(){return lastOperationType;}
void dtKitStoreBegin(){
 // Board::begin() already mounted SD using its own SPI instance.
 // A second SD.begin() with another SPIClass can destabilize the bus.
 ready=Board::sdReady();
 if(ready){if(!SD.exists(ROOT))ready=SD.mkdir(ROOT);if(ready&&!SD.exists(DIR))ready=SD.mkdir(DIR);}
 Serial.printf("DT KIT STORAGE: %s (slots 000..127)\n",ready?"SD READY":"SD UNAVAILABLE");
 if(ready){if(load(0))Serial.println(internalFallback?"DT KIT BOOT: internal CLASSIC loaded":"DT KIT BOOT: K000.rtd loaded");else Serial.println("DT KIT BOOT: K000 unavailable, internal CLASSIC retained");}
 else Serial.println("DT KIT BOOT: SD unavailable, internal CLASSIC retained");
}
void dtKitRequestLoad(uint8_t slot){if(slot<=127){lastResult=0;pending=slot;}}
void dtKitRequestSave(uint8_t slot){if(slot<=127){lastResult=0;pendingSave=slot;}}
uint8_t dtKitCurrentSlot(){return currentSlot;}
bool dtKitSDReady(){return ready;}
uint32_t dtKitResultRevision(){return resultRevision;}
int dtKitLastResult(){return lastResult;}
void dtKitRequestName(uint8_t slot){if(slot<=127)pendingName=slot;}
uint32_t dtKitNameRevision(){return nameRevision;}
uint8_t dtKitNameSlot(){return nameSlot;}
bool dtKitNameValid(){return nameValid;}
void dtKitCopyName(char *dst,size_t cap){if(!dst||!cap)return;strncpy(dst,previewName,cap-1);dst[cap-1]=0;}
void dtKitCopyCurrentName(char *dst,size_t cap){if(!dst||!cap)return;strncpy(dst,currentName,cap-1);dst[cap-1]=0;}
void dtKitStoreService(){
 if(renamePending){renamePending=false;if(strcmp(currentName,requestedRename)!=0)__atomic_store_n(&nameDirty,true,__ATOMIC_RELAXED);strncpy(currentName,requestedRename,23);currentName[23]=0;currentRevision++;Serial.printf("DT KIT RENAME: %s (unsaved)\n",currentName);}
 int nameReq=pendingName;
 if(nameReq>=0){
  pendingName=-1;
  DTKitPayload p{};bool internal=false;
  bool ok=resolveKit((uint8_t)nameReq,p,internal);
  nameSlot=(uint8_t)nameReq;nameValid=ok;
  if(ok){if(internal)snprintf(previewName,sizeof(previewName),"%s (INTERNAL)",p.name);else{memcpy(previewName,p.name,sizeof(previewName));previewName[23]=0;}}
  else previewName[0]=0;
  nameRevision++;
 }
 int slot=pending;
 if(slot>=0){pending=-1;bool ok=load((uint8_t)slot);lastOperationSlot=slot;lastOperationType=1;lastResult=ok?1:-1;resultRevision++;Serial.printf("DT KIT GUI/PC LOAD %d: %s\n",slot,ok?"OK":"FAILED");return;}
 slot=pendingSave;
 if(slot>=0){pendingSave=-1;bool ok=save((uint8_t)slot);lastOperationSlot=slot;lastOperationType=2;lastResult=ok?1:-1;resultRevision++;Serial.printf("DT KIT GUI SAVE %d: %s\n",slot,ok?"OK":"FAILED");}
}
void dtKitConsole(const char *cmd){
 if(!strncmp(cmd,"NAME ",5)){
  if(strcmp(currentName,cmd+5)!=0)__atomic_store_n(&nameDirty,true,__ATOMIC_RELAXED);
  memset(currentName,0,sizeof(currentName));strncpy(currentName,cmd+5,sizeof(currentName)-1);
  currentRevision++;Serial.printf("DT KIT NAME: %s\n",currentName);return;
 }
 if(!strcmp(cmd,"STATUS")){
  Serial.printf("DT KIT: SD=%u slot=%u name=%s\n",ready,currentSlot,currentName);return;
 }
 if(!strncmp(cmd,"SAVE ",5)||!strncmp(cmd,"LOAD ",5)){
  bool isSave=cmd[0]=='S';char *end=nullptr;long slot=strtol(cmd+5,&end,10);
  if(end==cmd+5||*end||slot<0||slot>127){Serial.println("DT KIT: use slots 000..127");return;}
  bool ok=isSave?save((uint8_t)slot):load((uint8_t)slot);
  lastOperationSlot=(int)slot;lastOperationType=isSave?2:1;lastResult=ok?1:-1;resultRevision++;
  Serial.printf("DT KIT %s %ld: %s\n",isSave?"SAVE":"LOAD",slot,ok?"OK":"FAILED");return;
 }
 Serial.println("DT KIT commands: STATUS | NAME <text> | SAVE 016 | LOAD 016");
}
