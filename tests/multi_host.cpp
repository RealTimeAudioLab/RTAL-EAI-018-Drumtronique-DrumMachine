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
static DTMultiLocks multi{};
static void hook(){uint8_t h[10];DTStepHit l[10];seq.quantum(h,l);for(unsigned t=0;t<10;t++){if(h[t]){setHitPatch(t,l[t]);drum_hit_isr(t,h[t],0);}else if(!seq.running&&appliedLockActive[t])setBasePatch(t);}}
int main(){
 drum_init();for(unsigned t=0;t<10;t++){patches[t]=DRUM_KITS[0].pat[t<8?t:t-2];setBasePatch(t);}drum_patch_t original[10];memcpy(original,patches,sizeof(original));
 DTStepHit l{};l.param=2;l.value=11;for(unsigned i=0;i<24;i++)l.multi[i]=1+(i*127/23);setHitPatch(0,l);drum_cfg_t got=drum_cfg[0];drum_patch_t temp=original[0];for(unsigned i=0;i<24;i++)temp.p[i]=l.multi[i]-1;drum_set_patch(0,&temp);assert(!memcmp(&got,&drum_cfg[0],sizeof(got)));assert(appliedLock[0].active());setHitPatch(0,{});drum_cfg_t base=drum_cfg[0];drum_set_patch(0,&original[0]);assert(!memcmp(&base,&drum_cfg[0],sizeof(base)));
 // Song base and multi locks, same lock on different base, then editor restoration.
 uint8_t songBase[24];memset(songBase,40,24);DTStepHit songLock{};songLock.multi[3]=100;setHitPatch(0,songLock,songBase);got=drum_cfg[0];memcpy(temp.p,songBase,24);temp.p[3]=99;drum_set_patch(0,&temp);assert(!memcmp(&got,&drum_cfg[0],sizeof(got)));memset(songBase,80,24);setHitPatch(0,songLock,songBase);got=drum_cfg[0];memcpy(temp.p,songBase,24);temp.p[3]=99;drum_set_patch(0,&temp);assert(!memcmp(&got,&drum_cfg[0],sizeof(got)));setHitPatch(0,songLock);got=drum_cfg[0];temp=original[0];temp.p[3]=99;drum_set_patch(0,&temp);assert(!memcmp(&got,&drum_cfg[0],sizeof(got)));setHitPatch(0,{});assert(!appliedSongBase[0]&&!appliedLockActive[0]);assert(!memcmp(original,patches,sizeof(original)));puts("PASS: song kit base + locks, kit switch with same lock, editor patch restored");
 // Legacy V2 plus a distinct V3 lock, with raw 0 and 127 representable.
 l={};l.param=1;l.value=0;l.multi[1]=128;setHitPatch(0,l);got=drum_cfg[0];temp=original[0];temp.p[0]=0;temp.p[1]=127;drum_set_patch(0,&temp);assert(!memcmp(&got,&drum_cfg[0],sizeof(got)));setBasePatch(0);
 seq.multi=&multi;seq.p.tempo=300;seq.p.swing=45;memset(seq.p.cell,0,sizeof(seq.p.cell));seq.p.cell[0][0][0]=100;seq.adv.step[0][0][0].timing=7;multi.step[0][0][0][0]=1;multi.step[0][0][0][23]=128;seq.start(true);uint8_t h[10];DTStepHit locks[10];seq.quantum(h,locks);assert(h[0]&&locks[0].multi[0]==1&&locks[0].multi[23]==128);multi.step[0][0][0][0]=100;unsigned rat=1;while(seq.hits==1){seq.quantum(h,locks);if(h[0]){assert(locks[0].multi[0]==1&&locks[0].multi[23]==128);++rat;}}assert(rat==8);seq.stop();
 // Dense worst-case grid: 24 active locks, 10 tracks, 8 ratchets, 300 BPM.
 for(unsigned t=0;t<10;t++)for(unsigned s=0;s<16;s++){seq.p.cell[0][t][s]=100;seq.adv.step[0][t][s].timing=7;for(unsigned i=0;i<24;i++)multi.step[0][t][s][i]=1+((original[t].p[i]+s+t)%128);}
 assert(dtMultiValid(multi));multi.step[3][9][63][23]=129;assert(!dtMultiValid(multi));multi.step[3][9][63][23]=0;
 seq.start(true);unsigned nonzero=0;for(unsigned b=0;b<1000;b++){int32_t mix[512]{};drum_render(mix,256);for(auto x:mix){assert(x>=-32767&&x<=32767);nonzero+=x!=0;}}assert(nonzero);seq.stop();int32_t mix[512]{};drum_render(mix,256);for(auto x:appliedLock)assert(!x.active());assert(!memcmp(original,patches,sizeof(original)));puts("PASS: 24 simultaneous locks, V2+V3 merge, 0/127, ratchet snapshots, 1000 dense DSP blocks, stop restores kit");
}
