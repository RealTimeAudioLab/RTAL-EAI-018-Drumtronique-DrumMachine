#include "../DT_SeqCore.h"
#include <cassert>
#include <cstdio>
#define DRUM_NCH 10u
static void hook();
#define DRUM_BLOCK_HOOK() hook()
#include "../drum.c"
#include "../kits.c"
static DTSeqCore seq;
static void hook(){uint8_t h[10];seq.quantum(h);for(unsigned i=0;i<10;i++)if(h[i])drum_hit_isr(i,h[i],0);}
int main(){drum_init();for(unsigned i=0;i<10;i++)drum_set_patch(i,&DRUM_KITS[0].pat[i<8?i:i-2]);seq.p.tempo=300;for(unsigned t=0;t<10;t++)for(unsigned s=0;s<16;s++)seq.p.cell[0][t][s]=100;seq.start(true);unsigned nonzero=0;for(unsigned b=0;b<1000;b++){int32_t mix[512]{};drum_render(mix,256);for(int v:mix){assert(v>=-32767&&v<=32767);if(v)nonzero++;}}assert(nonzero&&seq.hits>100);printf("PASS DSP hook: %u steps, %u nonzero samples\n",seq.hits,nonzero);}
