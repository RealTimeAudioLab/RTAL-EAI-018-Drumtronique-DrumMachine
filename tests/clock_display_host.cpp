#include "../DT_ClockDisplay.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
int main(){
 DTClockDisplay d;uint32_t now=100;assert(d.bpm(now)==0);d.tick(now);assert(!d.bpm(now));
 for(int i=0;i<3;i++){now+=20833;d.tick(now);assert(!d.bpm(now));}
 now+=20833;d.tick(now);assert(d.bpm(now)==120);
 // 0.8 ms peak-to-peak jitter, deliberately alternating and bursty.
 const int jit[]={400,-400,350,400,-350,-400,0,0};
 for(int i=0;i<1000;i++){now+=20833+jit[i%8];d.tick(now);assert(d.bpm(now)==120);}
 // Real tempo change must still be reflected, not frozen.
 for(int i=0;i<120;i++){now+=19531;d.tick(now);d.bpm(now);}assert(d.bpm(now)==128);
 assert(d.bpm(now+599999)==128);assert(!d.bpm(now+600000));
 now+=700000;d.tick(now);assert(!d.bpm(now));for(int i=0;i<4;i++){now+=25000;d.tick(now);}assert(d.bpm(now)==100);
 // Reconnect without a view call during the outage.
 now+=1000000;d.tick(now);assert(!d.bpm(now));for(int i=0;i<4;i++){now+=8333;d.tick(now);}assert(d.bpm(now)==300);
 // wrap-safe unsigned tick subtraction, and display update throttling.
 DTClockDisplay w;now=0xffff0000u;w.tick(now);for(int i=0;i<4;i++){now+=20833;w.tick(now);}assert(w.bpm(now)==120);
 for(int i=0;i<10;i++){now+=16667;w.tick(now);assert(w.bpm(now)==120);} // <250 ms
 for(int i=0;i<100;i++){now+=16667;w.tick(now);w.bpm(now);}assert(w.bpm(now)==150);
 // Single too-short/too-long interval does not corrupt filtered display.
 now+=1000;w.tick(now);assert(w.bpm(now)==150);now+=100000;w.tick(now);assert(w.bpm(now)==150);
 puts("PASS: EXT BPM acquisition, 1000 jittered ticks, tempo changes, 250 ms throttle, timeout/reconnect, micros wrap, invalid intervals");
}
