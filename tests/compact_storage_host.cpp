#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
uint32_t mockMicros=0;FakeSD SD{};namespace Board{bool sdReady(){return true;}}
static std::vector<unsigned char> bytes(const char *path){std::ifstream f(SD.path(path),std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static const char *file="/RTAL_DRUMTRONIQUE/PATTERNS/P120.rtp",*tmp="/RTAL_DRUMTRONIQUE/PATTERNS/P120.tmp";
static DTSeqView view(){DTSeqView v{};dtSeqView(0,0,v);return v;}
static bool status(const char *text){char b[64];dtSeqStorageStatus(b,sizeof(b));return strstr(b,text)!=nullptr;}
static void save(){dtSeqRequest(2,120);dtSeqService();}
static void load(unsigned i){dtSeqRequest(1,i);dtSeqService();}
static void check(unsigned v,unsigned n){auto b=bytes(file);assert(b.size()==n&&b[4]==v&&b[5]==0);assert(!view().dirty);}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();load(0);dtSeqRename("COMPACT TEST");save();check(1,2612);assert(status("OK V1"));auto v1=bytes(file);
 dtSeqAdvancedEdit(0,0,ADV_RATCHET,3);save();check(2,12934);assert(status("OK V2"));auto v2=bytes(file);
 dtSeqSetLock(0,0,0,0);dtSeqSetLock(0,0,23,127);save();check(3,74374);assert(status("OK V3"));auto v3=bytes(file);
 mockReadFail=1;load(120);assert(view().locks[0]==1&&view().locks[23]==128&&view().extra.ratchet()==4&&mockReadFail==0);
 dtSeqClearLocks(0,0);save();check(2,12934);assert(bytes(file)==v2);dtSeqAdvancedEdit(0,0,ADV_RATCHET,-3);save();check(1,2612);assert(bytes(file)==v1);
 puts("PASS: V1/V2/V3 smallest byte-preserving format, exact reverse migration, 0/127 locks, retry, 1024-byte transfer ceiling");
 dtSeqRename("FAILURE TEST");mockWriteFail=1;save();assert(view().dirty&&bytes(file)==v1&&status("WRITE ERROR"));assert(!SD.exists(tmp));
 mockRenameFailFrom=tmp;save();assert(view().dirty&&bytes(file)==v1&&status("RENAME ERROR"));assert(!SD.exists(tmp));
 save();assert(!view().dirty);auto success=bytes(file);assert(success!=v1);
 mockReadFail=4;load(120);assert(status("READ ERROR")&&!strcmp(view().name,"FAILURE TEST"));
 SD.remove("/RTAL_DRUMTRONIQUE/PATTERNS/P121.rtp");load(121);assert(status("FILE NOT FOUND")&&view().slot==120);
 // Existing main CRC corruption must not displace a valid backup.
 {std::fstream f(SD.path(file),std::ios::binary|std::ios::in|std::ios::out);f.seekp(100);f.put((char)(success[100]^1));}
 load(120);assert(status("BACKUP OK")&&!strcmp(view().name,"COMPACT TEST"));dtSeqRename("RECOVERED");save();assert(!view().dirty&&bytes("/RTAL_DRUMTRONIQUE/PATTERNS/P120.bak")==v1);
 puts("PASS: write/rename rollback, read retry limit, diagnostics, corrupt-primary recovery retains valid backup");
}
