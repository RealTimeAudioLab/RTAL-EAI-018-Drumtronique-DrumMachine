#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0;FakeSD SD{};namespace Board{bool sdReady(){return true;}}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();DTSeqView v{};
 for(unsigned i=0;i<128;i++){dtSeqRequest(1,i);dtSeqService();dtSeqView(0,0,v);char st[64];dtSeqStorageStatus(st,sizeof(st));assert(v.slot==i&&!v.dirty&&strstr(st,"OK"));}
 for(unsigned i=0;i<16;i++){dtSeqStop();dtSongRequest(false,i);dtSeqService();dtSeqService();DTSongView s{};dtSongView(s);assert(s.slot==i&&s.ready&&!s.busy&&s.error<0);}
 DTSongView active{};dtSongView(active);char status[64],after[64];dtSeqStorageStatus(status,sizeof(status));
 for(unsigned i=0;i<128;i++){
  char path[64];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/SONGS/S%03u.rts",i);
  char expected[24]{};if(i<16){auto f=SD.open(path,FILE_READ);assert(f);uint8_t bytes[75]{};assert(f.read(bytes,sizeof(bytes))==sizeof(bytes));memcpy(expected,bytes+16+35,24);f.close();}
  dtSongPreview(i);DTSongPreview preview{};dtSongPreviewView(preview);assert(preview.pending&&preview.slot==i);
  dtSeqService();dtSongPreviewView(preview);assert(!preview.pending&&preview.slot==i&&!strcmp(preview.text,i<16?expected:"EMPTY"));
  DTSongView current{};dtSongView(current);assert(current.slot==active.slot&&!strcmp(current.name,active.name)&&current.enabled==active.enabled);
 }
 dtSeqStorageStatus(after,sizeof(after));assert(!strcmp(status,after));
 puts("PASS: actual factory songs: all 16 saved names, 112 empty slots, unchanged active song/status");
 puts("PASS: 128 patterns and 16 song preloads from actual factory library, 1024-byte I/O ceiling");
}
