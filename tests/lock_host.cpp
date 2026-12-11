#include "../DT_SeqCore.h"
#include <cassert>
#include <cstdio>
#define DRUM_NCH 10u
static void hook();
#define DRUM_BLOCK_HOOK() hook()
#include "../drum.c"
#include "../kits.c"
static drum_patch_t patches[DRUM_NCH];
#include "../DT_SeqPatch.h"
static DTSeqCore seq;
static void hook(){uint8_t h[10];DTStepHit locks[10];seq.quantum(h,locks);for(unsigned i=0;i<10;i++){if(h[i]){setHitPatch(i,locks[i]);drum_hit_isr(i,h[i],0);}else if(!seq.running&&appliedLockActive[i])setBasePatch(i);}}
int main(){drum_init();for(unsigned i=0;i<10;i++){patches[i]=DRUM_KITS[0].pat[i<8?i:i-2];setBasePatch(i);}drum_patch_t original[10];memcpy(original,patches,sizeof(patches));
 for(unsigned par=1;par<=24;par++){uint8_t val=(patches[0].p[par-1]+64)%128;setHitPatch(0,{(uint8_t)par,val});drum_cfg_t locked=drum_cfg[0];drum_patch_t temp=original[0];temp.p[par-1]=val;drum_set_patch(0,&temp);assert(!memcmp(&locked,&drum_cfg[0],sizeof(locked)));setHitPatch(0,{});drum_cfg_t restored=drum_cfg[0];drum_set_patch(0,&original[0]);assert(!memcmp(&restored,&drum_cfg[0],sizeof(restored)));}
 seq.p.tempo=300;seq.p.swing=45;for(unsigned t=0;t<10;t++)for(unsigned s=0;s<16;s++){seq.p.cell[0][t][s]=100;seq.adv.step[0][t][s]={0,7,(uint8_t)(s%24+1),(uint8_t)(s*7)};}seq.start(true);unsigned nonzero=0;for(unsigned b=0;b<1000;b++){int32_t mix[512]{};drum_render(mix,256);for(int v:mix){assert(v>=-32767&&v<=32767);if(v)nonzero++;}}assert(nonzero&&seq.hits>100);seq.stop();int32_t mix[512]{};drum_render(mix,256);for(auto l:appliedLock)assert(!l.active());assert(!memcmp(original,patches,sizeof(patches)));puts("PASS: all 24 lock parameters, restore, 1000 DSP blocks with 10 tracks and 8 ratchets, kit unchanged");}
