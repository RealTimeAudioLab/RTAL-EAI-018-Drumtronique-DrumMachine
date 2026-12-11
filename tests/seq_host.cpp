#include "../DT_SeqCore.h"
#include <cassert>
#include <cstdio>
#include <vector>
static constexpr unsigned Q=16;
static void untilHit(DTSeqCore &s,uint8_t *h){uint32_t n=s.hits;unsigned limit=5000;while(s.hits==n&&limit--)s.quantum(h);assert(s.hits==n+1);}
int main(){
 assert(!dtClockDue(7999,0));assert(dtClockDue(8000,0));assert(dtClockDue(0x00001f30,0xfffffff0));
 uint8_t h[10];DTSeqCore s;assert(dtPatternValid(s.p));assert(sizeof(DTPattern)==2596);
 for(int bpm: {40,120,300})for(int swing: {0,15,45}){
  DTSeqCore t;t.p.tempo=bpm;t.p.swing=swing;t.start(true);uint64_t start=t.frame;
  for(unsigned i=0;i<128;i++){untilHit(t,h);uint64_t expected=start+i*t.base()+((i&1)?t.base()*swing/100:0);assert(t.lastOn>=expected-((expected>128)?128:0));assert(t.lastOn<=expected+(Q<<16)+128);assert(t.current==i%16);}
 }
 s.p.mute=1;s.start(true);s.quantum(h);assert(h[0]==0&&h[3]>0);s.stop();s.p.mute=0;s.p.solo=1;s.setCell(0,0,0,128|120);s.start(true);s.quantum(h);assert(h[0]==127&&h[3]==0);s.stop();s.p.solo=0;
 s.setLength(0,32);s.setLength(1,64);s.start(true);untilHit(s,h);s.setVariation(1);for(int i=1;i<32;i++){untilHit(s,h);assert(s.currentVar==0&&s.current==i);}untilHit(s,h);assert(s.currentVar==1&&s.current==0);s.stop();
 s.setVariation(2);s.setExternal(true);s.clock(0xF8,1000);s.quantum(h);assert(s.current==255);s.clock(0xFA,2000);s.quantum(h);assert(s.current==255);s.clock(0xF8,22000);s.quantum(h);assert(s.current==0);for(int i=1;i<=6;i++){s.clock(0xF8,22000+20833*i);s.quantum(h);}assert(s.current==1);s.clock(0xFC,160000);s.quantum(h);assert(s.current==255);s.clock(0xFB,170000);s.clock(0xF8,180000);s.quantum(h);assert(s.current==2);s.clock(0xFA,190000);s.clock(0xF8,200000);s.quantum(h);assert(s.current==0);
 s.stop();s.rec=1;s.cursor=15;s.record(9,77);assert(s.p.cell[2][9][15]==77&&s.cursor==0);s.rec=2;uint32_t rev=s.revision;s.record(9,100);assert(s.revision==rev);s.setExternal(false);s.start(true);s.quantum(h);s.record(9,90);assert(s.p.cell[2][9][0]==90);for(int i=0;i<200;i++)s.quantum(h);s.record(8,91);assert(s.p.cell[2][8][1]==91);
 DTPattern p=s.p;p.tempo=39;assert(!dtPatternValid(p));p=s.p;p.cell[0][0][0]=128;assert(!dtPatternValid(p));p=s.p;p.length[0]=17;assert(!dtPatternValid(p));p=s.p;s.replace(p);assert(!s.running&&s.revision==s.clean&&s.rec==0);
 DTSeqCore e;e.setExternal(true);e.p.swing=45;e.clock(0xFA,0);e.clock(0xF8,1000);e.quantum(h);for(int i=1;i<=6;i++){e.clock(0xF8,1000+i*20833);e.quantum(h);}assert(e.pending&&e.current==0);e.clock(0xFC,140000);for(int i=0;i<1000;i++)e.quantum(h);assert(e.current==255&&!e.pending&&e.hits==1);
 puts("PASS: pattern ABI, 9 tempo/swing combinations x128 steps, mute/solo/accent, A/B transitions, 32/64 lengths, external transport, recording, validation, stop cancels swing");
}
