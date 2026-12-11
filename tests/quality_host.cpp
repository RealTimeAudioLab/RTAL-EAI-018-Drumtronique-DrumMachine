#include "../DT_PerfStats.h"
#include "../DT_SeqCore.h"
#include <cassert>
#include <cstdio>
#define DRUM_NCH 10u
#include "../drum.c"
#include "../kits.c"
static drum_patch_t patches[DRUM_NCH];
#include "../DT_SeqPatch.h"
#include "../DT_Panic.h"
int main(){
 DTPerfStats s;assert(s.dspAvg()==0&&s.workAvg()==0);s.record(1000,2000,5800,false,5805);s.record(2000,5900,7000,true,5805);assert(s.blocks==2&&s.dspAvg()==1500&&s.workAvg()==3950&&s.dspMax==2000&&s.workMax==5900&&s.totalMax==7000&&s.xruns==1&&s.misses==1);s=DTPerfStats{};assert(s.blocks==0&&s.workMax==0&&s.misses==0);puts("PASS: monitor averages, peaks, deadlines, xrun count and reset");
 drum_init();for(unsigned t=0;t<10;t++){patches[t]=DRUM_KITS[0].pat[t<8?t:t-2];setBasePatch(t);}assert(patchUpdates==10);auto old=patchUpdates;setBasePatch(0);assert(patchUpdates==old);
 DTStepHit l{};l.multi[1]=patches[0].p[1]+1;setHitPatch(0,l);assert(patchUpdates==old&&appliedLockActive[0]);setHitPatch(0,{});assert(patchUpdates==old&&!appliedLockActive[0]);
 l.multi[1]=((patches[0].p[1]+1)%128)+1;setHitPatch(0,l);assert(patchUpdates==old+1);auto cfg=drum_cfg[0];setHitPatch(0,l,patches[0].p);assert(patchUpdates==old+1&&!memcmp(&cfg,&drum_cfg[0],sizeof(cfg))&&appliedSongBase[0]);setBasePatch(0);assert(patchUpdates==old+2);puts("PASS: effective patch cache avoids duplicate coefficient updates, restores base across song/edit transitions");
 drum_trigger(0,110,0);int32_t buf[512]{};drum_render(buf,256);assert(drum_v[0].on);drum_trigger(1,100,0);dtSilenceDrums(false);assert(drum_v[0].on&&drum_v[1].seen==drum_req[1].seq);dtSilenceDrums(true);memset(buf,0,sizeof(buf));drum_render(buf,256);for(auto x:buf)assert(x==0);for(auto &v:drum_v)assert(!v.on);drum_trigger(0,100,0);drum_render(buf,256);bool any=false;for(auto x:buf)any|=x!=0;assert(any);puts("PASS: soft panic cancels pending notes, hard panic silences all voices, new notes still sound");
}
