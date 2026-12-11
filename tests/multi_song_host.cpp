#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
#include <vector>
uint32_t mockMicros=0; FakeSD SD{};namespace Board{bool sdReady(){return true;}}
uint32_t crc(const void *ptr,size_t n,uint32_t c=~0u){auto b=(const uint8_t*)ptr;while(n--){c^=*b++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u&(0u-(c&1)));}return c;}
void fixture(int slot,bool v3){DTPattern p{};strcpy(p.name,"SONG FIXTURE");p.tempo=300;DTAdvanced a{};DTMultiLocks m{};for(unsigned v=0;v<4;v++){p.length[v]=v==1?32:16;p.cell[v][slot*4+v][0]=100;if(v3)m.step[v][slot*4+v][0][23]=128;}uint32_t bytes=sizeof(p)+(v3?sizeof(a)+sizeof(m):0),c=crc(&p,sizeof(p));if(v3){c=crc(&a,sizeof(a),c);c=crc(&m,sizeof(m),c);}uint32_t h[]={0x50544452,(uint32_t)(0x100000|(v3?3:1)),bytes,~c};char path[80];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/PATTERNS/P%03d.rtp",slot);FILE*f=fopen(SD.path(path).c_str(),"wb");assert(f);fwrite(h,1,16,f);fwrite(&p,1,sizeof(p),f);if(v3){fwrite(&a,1,sizeof(a),f);fwrite(&m,1,sizeof(m),f);}fclose(f);}
void legacyV2(){uint8_t p[59]{};p[0]=1;p[1]=1;p[2]=2;memset(p+18,1,16);p[34]=1;strcpy((char*)p+35,"OLD V2");uint32_t h[]={0x47534452,0x100002,59,~crc(p,59)};FILE*f=fopen(SD.path("/RTAL_DRUMTRONIQUE/SONGS/S002.rts").c_str(),"wb");assert(f);fwrite(h,1,16,f);fwrite(p,1,59,f);fclose(f);}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];fixture(0,true);fixture(1,false);dtSeqBegin();dtSongEdit(0,7,-1);dtSongEdit(0,10,1);dtSongEdit(0,13);dtSeqRequest(1,1);dtSeqService();dtSeqRename("EDITOR UNSAVED");DTSeqView original{};dtSeqView(0,0,original);assert(original.slot==1&&original.dirty);
 dtSongEdit(0,2,-1); // length 3
 dtSongEdit(0,1); // loop off
 dtSongEdit(0,5,1); // EDIT -> P000
 dtSongEdit(1,5,2); // EDIT -> P001
 dtSongEdit(2,5,1); // EDIT -> P000 (dedup)
 dtSongEdit(0,3,-1); // A -> ABCD
 dtSongEdit(0,4,1); // two chains
 dtSongEdit(1,3,3); // B -> AB
 dtSongEdit(2,3,1); // C -> D
 dtSongEdit(0,0); // ON
 DTSongView v{};dtSongView(v);assert(v.enabled&&!v.ready&&v.busy);dtSeqPlay();dtSongView(v);assert(!v.running);dtSeqService();dtSongView(v);assert(v.ready&&v.done==2&&v.total==2);dtSongRename("MULTI TEST");dtSongRequest(true,7);dtSeqService();dtSongEdit(0,0);dtSongRequest(false,7);dtSeqService();dtSongView(v);assert(v.enabled&&!v.running&&!v.ready&&v.song.var[0]==5&&v.song.var[1]==4&&v.song.pattern[1]==1);dtSeqService();dtSongView(v);assert(v.ready&&v.total==2);dtSeqPlay();unsigned before=SD.opens;
 const int expected[]={0,1,2,3,0,1,2,3,4,5,3};unsigned count=0;bool run=true;uint8_t h[10];DTStepHit locks[10];for(unsigned q=0;q<200000&&run;q++){dtSeqAudio(h,locks,&run);for(int t=0;t<10;t++)if(h[t]){assert(count<sizeof(expected)/sizeof(*expected)&&t==expected[count]);dtSongView(v);assert(v.activePattern==(t>=4?1:0));assert(v.activeVar==t%4);assert(locks[t].multi[23]==(t<4?128:0));assert(v.pos==(count<8?0:count<10?1:2));assert(v.repeat==(count>=4&&count<8?1:0));count++;}}assert(!run&&count==11&&SD.opens==before);dtSongView(v);assert(v.ended);DTSeqView editor{};dtSeqView(0,0,editor);assert(editor.slot==original.slot&&editor.revision==original.revision&&editor.dirty&&!strcmp(editor.name,original.name));puts("PASS: actual multi-pattern audio triggers, V1/V3 locks, ABCD x2, AB, D, dedup, zero SD opens during play, editor preserved, song V3 roundtrip");
 // Missing file: P126 absent. Block GUI and external start, recover on retry.
 SD.remove("/RTAL_DRUMTRONIQUE/PATTERNS/P126.rtp");dtSongEdit(0,5,-3); // P000 -> P126
 dtSeqService();dtSongView(v);assert(!v.ready&&v.error==126);dtSeqSync();dtSeqRealtime(0xFA,10000);dtSeqRealtime(0xF8,20000);dtSongView(v);assert(!v.running);dtSongEdit(0,5,3);dtSeqService();dtSongView(v);assert(v.ready&&!v.running);dtSeqRealtime(0xFA,30000);dtSeqRealtime(0xF8,40000);dtSeqAudio(h,locks,&run);assert(run&&h[0]==100);dtSeqRealtime(0xFC,50000);dtSongView(v);assert(!v.running);dtSeqSync();
 // Legacy V2 read uses EDIT and restores SONG ON. Save cache source then invalidate and reload.
 legacyV2();dtSongRequest(false,2);dtSeqService();dtSongView(v);assert(v.enabled&&v.ready&&v.song.pattern[0]==255&&v.song.var[0]==2&&!strcmp(v.name,"OLD V2"));
 dtSongRequest(false,7);dtSeqService();dtSeqService();dtSongView(v);assert(v.ready);dtSongEdit(0,0);dtSeqRequest(1,0);dtSeqService();dtSeqVar(0);dtSeqToggle(0,0);dtSeqRequest(2,0);dtSeqService();dtSongEdit(0,0);dtSeqService();dtSeqPlay();dtSeqAudio(h,locks,&run);assert(run&&!h[0]);dtSeqStop();puts("PASS: missing-file start inhibition, external FA/FC after readiness, genuine V2 migration, cache refresh after pattern save");
 // Maximal song cache, all 16 different patterns: 1.19 MB payload. Reuse V1/V3 bank files.
 dtSongEdit(0,0);dtSongEdit(0,2,13); // 3 -> 16
 for(unsigned i=0;i<16;i++){dtSongView(v);int old=v.song.pattern[i]==255?128:v.song.pattern[i];dtSongEdit(i,5,129+i-old);dtSongView(v);dtSongEdit(i,3,6-v.song.var[i]);dtSongView(v);dtSongEdit(i,4,17-v.song.repeats[i]);}
 dtSongEdit(0,0);dtSeqService();dtSongView(v);assert(v.ready&&v.total==16&&v.done==16);dtSeqPlay();dtSeqAudio(h,locks,&run);assert(run);dtSeqStop();puts("PASS: maximum 16 unique pattern cache");
 // Clocked transitions between two independent patterns, no additional SD reads.
 dtSongEdit(0,2,-14); // 16 -> 2
 dtSeqService();dtSeqSync();dtSeqRealtime(0xFA,100000);before=SD.opens;unsigned hits=0;uint32_t us=100000;
 for(int i=0;i<200;i++){us+=8333;dtSeqRealtime(0xF8,us);for(int k=0;k<24;k++){dtSeqAudio(h,locks,&run);if(h[4]){dtSongView(v);assert(v.activePattern==1&&v.pos==1);hits++;}}}
 assert(hits==1&&SD.opens==before);dtSeqRealtime(0xFC,us+1);puts("PASS: external clock cross-pattern boundary with no SD opens");

}
