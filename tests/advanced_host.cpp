#include "../DT_SeqCore.h"
#include <cassert>
#include <cstdio>
#include <vector>
static void nextStep(DTSeqCore &s,uint8_t *h){uint32_t n=s.hits;unsigned limit=6000;while(s.hits==n&&limit--)s.quantum(h);assert(s.hits==n+1);}
int main(){
 uint8_t h[10]; DTStepHit locks[10];
 // Check all tempos, swing extremes and ratchet counts, including delayed events.
 unsigned combinations=0;
 for(int bpm: {40,120,300})for(int swing: {0,15,45})for(int rat=1;rat<=8;rat++)for(int delay: {0,12,25}){
  DTSeqCore s;memset(s.p.cell,0,sizeof(s.p.cell));s.p.tempo=bpm;s.p.swing=swing;s.p.cell[0][0][0]=100;s.p.cell[0][0][1]=100;
  for(int i=0;i<2;i++)s.adv.step[0][0][i]={0,(uint8_t)((delay<<3)|(rat-1)),7,93};s.start(true);
  unsigned counts[2]{};uint64_t first[2]{},last[2]{};
  while(s.hits<3){const uint64_t frame=s.frame;s.quantum(h,locks);if(h[0]){unsigned st=s.current;assert(st<2&&locks[0].param==7&&locks[0].value==93&&h[0]==100);uint64_t delta=s.base()*(100+(st? -swing:swing))/100;uint64_t expected=s.lastOn+delta*delay/100+((delta-delta*delay/100)/rat)*counts[st];assert(frame>=expected&&frame<expected+(16ULL<<16));if(!counts[st])first[st]=frame;else assert(frame>last[st]);last[st]=frame;counts[st]++;}}
  assert(counts[0]==(unsigned)rat&&counts[1]==(unsigned)rat);combinations++;
 }
 DTSeqCore s;memset(s.p.cell,0,sizeof(s.p.cell));s.p.cell[0][0][0]=100;s.adv.step[0][0][0].probability=1;s.start(true);s.quantum(h);assert(!h[0]);s.stop();s.adv.step[0][0][0].probability=0;s.start(true);s.quantum(h);assert(h[0]);s.stop();
 // Interior probabilities: deterministic seeded RNG, not just endpoints.
 DTSeqCore prob;memset(prob.p.cell,0,sizeof(prob.p.cell));prob.p.tempo=300;for(unsigned i=0;i<16;i++){prob.p.cell[0][0][i]=100;prob.adv.step[0][0][i].probability=51;}prob.start(true);unsigned chosen=0;for(int i=0;i<256;i++){nextStep(prob,h);if(h[0])chosen++;}assert(chosen>90&&chosen<166);
 // Length 5 continues across a 16-step master cycle. Reverse, ping-pong and random.
 for(unsigned dir=0;dir<4;dir++){DTSeqCore t;t.adv.trackLength[0][0]=5;t.adv.direction[0][0]=dir;t.start(true);for(unsigned i=0;i<48;i++){nextStep(t,h);unsigned k=i%8,st=t.trackCurrent[0];assert(st<5);if(dir==0)assert(st==i%5);if(dir==1)assert(st==4-i%5);if(dir==2)assert(st==(k<5?k:8-k));}}
 // Single-step ping-pong, longer tracks and master boundary chaining.
 DTSeqCore c;c.adv.trackLength[0][0]=1;c.adv.direction[0][0]=2;c.adv.trackLength[0][1]=64;c.adv.chain=15;c.start(true);for(unsigned i=0;i<80;i++){nextStep(c,h);assert(c.currentVar==(i/16)%4);if(c.currentVar==0){assert(c.trackCurrent[0]==0);assert(c.trackCurrent[1]==i%16);}}
 c.stop();c.adv.chain=3;c.setVariation(0);c.start(true);for(unsigned i=0;i<64;i++){nextStep(c,h);assert(c.currentVar==(i/16)%2);}
 // Cancel pending ratchets on stop; mute/solo suppresses pending hits.
 DTSeqCore r;r.adv.step[0][0][0].timing=7;r.start(true);r.quantum(h);assert(h[0]);r.p.mute=1;for(unsigned i=0;i<100;i++){r.quantum(h);assert(!h[0]);}r.stop();for(unsigned i=0;i<2000;i++){r.quantum(h);for(auto x:h)assert(!x);}
 // Realistic external ticks on the audio timeline at 120 BPM.
 DTSeqCore e;memset(e.p.cell,0,sizeof(e.p.cell));e.p.cell[0][0][0]=100;e.adv.step[0][0][0].timing=7;e.setExternal(true);e.clock(0xfa,0);unsigned tick=0,count=0;for(unsigned i=0;i<350;i++){uint32_t us=i*16ULL*1000000/44100;if(us>=tick*20833u){e.clock(0xf8,tick*20833u);tick++;}e.quantum(h);if(h[0])count++;}assert(count==8);e.clock(0xfc,130000);e.quantum(h);assert(!h[0]&&!e.running);
 assert(dtAdvancedValid(e.adv));e.adv.step[0][0][0].lockParam=25;assert(!dtAdvancedValid(e.adv));
 printf("PASS: %u advanced timing combinations (432 steps), probability endpoints, 4 directions, polymeter, AB/ABCD, ratchet stop/mute, external ratchets, validation\n",combinations);
}
