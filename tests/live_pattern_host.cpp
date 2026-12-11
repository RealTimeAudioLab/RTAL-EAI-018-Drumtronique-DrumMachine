#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0; FakeSD SD{};namespace Board{bool sdReady(){return true;}}
uint32_t crc(const void *ptr,size_t n){uint32_t c=~0u;auto b=(const uint8_t*)ptr;while(n--){c^=*b++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u&(0u-(c&1)));}return ~c;}
void fixture(unsigned id){static DTCachedPattern x{};x={};strcpy(x.p.name,id?"NEXT":"FIRST");x.p.tempo=id?150:120;for(unsigned v=0;v<4;v++){x.p.length[v]=16;x.p.cell[v][id][0]=100;}if(id)x.multi.step[0][id][0][3]=99;uint32_t h[]={0x50544452,0x100003,74358,crc(&x,74358)};char path[80];snprintf(path,sizeof(path),"/RTAL_DRUMTRONIQUE/PATTERNS/P%03u.rtp",id);FILE*f=fopen(SD.path(path).c_str(),"wb");assert(f);fwrite(h,1,16,f);fwrite(&x,1,74358,f);fclose(f);}
int main(int argc,char**argv){assert(argc==2);SD.root=argv[1];fixture(0);fixture(1);dtSeqBegin();DTSeqView v{};uint8_t h[10];DTStepHit locks[10];bool run;auto q=[&](){dtSeqAudio(h,locks,&run);};auto view=[&](){dtSeqView(0,0,v);};auto request=[&](int n){dtSeqRequest(1,n);dtSeqService();view();};dtSeqPlay();q();assert(run&&h[0]);request(1);assert(v.patternQueued&&v.slot==0&&v.running);unsigned opens=SD.opens;dtSeqPreview(2);dtSeqService();assert(SD.opens==opens);int i=0;for(;i<10000;i++){q();view();if(v.slot==1)break;assert(run&&!h[1]);}assert(i<10000&&i>5000&&run&&h[1]&&locks[1].multi[3]==99&&v.step==0&&!v.patternQueued&&SD.opens==opens&&v.tempo==150);puts("PASS: live pattern boundary switch, V3 locks, new tempo, no SD opens during commit");
 request(0);assert(v.patternQueued);dtSeqCancelPattern();view();assert(!v.patternQueued&&v.slot==1&&v.running);request(127); // existing fixture bank may contain 127; cancel if so
 if(v.patternQueued)dtSeqCancelPattern();SD.remove("/RTAL_DRUMTRONIQUE/PATTERNS/P127.rtp");request(127);assert(v.slot==1&&v.running&&!v.patternQueued);char st[64];dtSeqStorageStatus(st,sizeof(st));assert(strstr(st,"FAILED"));request(0);dtSeqStop();dtSeqService();view();assert(!v.running&&v.slot==0&&!v.patternQueued);puts("PASS: cancel, failed load retains playback, STOP commits ready pattern without restart");
 dtSeqPlay();dtSeqRollRate();dtSeqRollRate();dtSeqRollToggle(2);int count=0;for(int j=0;j<345;j++){q();if(h[2]){count++;assert(!locks[2].active());}}assert(count==4);dtSeqRollClear();for(int j=0;j<400;j++){q();assert(!h[2]);}dtSeqRollToggle(2);dtSeqStop();view();assert(!v.rollMask);puts("PASS: four synchronized roll subdivisions at 120 BPM, clear and stop");
 dtSeqSync();dtSeqRealtime(0xFA,10000);dtSeqRealtime(0xF8,20000);q();request(1);assert(v.patternQueued);uint32_t us=20000;for(int j=0;j<110&&v.patternQueued;j++){us+=20833;dtSeqRealtime(0xF8,us);for(int k=0;k<57;k++)q();view();}assert(v.slot==1&&v.running&&v.external&&!v.patternQueued);puts("PASS: external clock queued pattern switch without transport stop");dtSeqRealtime(0xFC,us+1);view();assert(!v.running&&!v.rollMask);
 // A roll is clock-anchored, and cannot repeat indefinitely after external clock loss.
 dtSeqRealtime(0xFA,us+1000);dtSeqRollToggle(2);dtSeqRealtime(0xF8,us+2000);int extHits=0;for(int j=0;j<1000;j++){q();if(h[2])extHits++;}assert(extHits==4);dtSeqRealtime(0xFC,us+3000);view();assert(!v.rollMask);
 dtSeqSync();dtSeqRequest(1,0);dtSeqService();dtSeqRollRate(); // 1/16
 dtSeqPlay();dtSeqRollToggle(2);count=0;for(int j=0;j<345;j++){q();if(h[2])count++;}assert(count==1);dtSeqStop();dtSeqRollRate(); // 1/32
 dtSeqPlay();dtSeqRollToggle(2);count=0;for(int j=0;j<345;j++){q();if(h[2])count++;}assert(count==2);dtSeqStop();
 dtSeqMute(2);dtSeqPlay();dtSeqRollToggle(2);for(int j=0;j<700;j++){q();assert(!h[2]);}dtSeqStop();dtSeqMute(2);puts("PASS: EXT clock loss limits roll to one step, 1/16 and 1/32 rates, programmed mute honored");
 dtSongEdit(0,7,-1); // LIVE kit, no fixture needed
 dtSongEdit(0,0);dtSeqService();dtSeqPlay();dtSeqRollToggle(2);count=0;for(int j=0;j<345;j++){q();if(h[2])count++;}assert(run&&count==2);dtSeqMute(2);for(int j=0;j<700;j++){q();assert(!h[2]);}dtSeqStop();view();assert(!v.rollMask);puts("PASS: song rolls and performance mute overlay");
}
