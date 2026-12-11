#include "DT_KitTransfer.h"
#include <cassert>
#include <cstdio>
#include <thread>
int main(){DTKitTransfer t;uint32_t a=t.begin();assert(t.cancel(a));uint32_t b=t.begin();assert(!t.claim(a));assert(!t.done(b));assert(t.claim(b));assert(!t.cancel(b));t.finish(b);assert(t.done(b));
 uint32_t payload=0;
 for(unsigned i=1;i<=2000;i++){payload=i;auto id=t.begin();std::thread audio([&]{if(t.claim(id)){assert(payload==i);payload=i+1;t.finish(id);}});bool cancelled=t.cancel(id);audio.join();if(cancelled){assert(!t.done(id)&&payload==i);}else{assert(t.done(id)&&payload==i+1);}}
 puts("PASS: kit transfer stale event rejection, atomic claim/cancel race, payload release/acquire publication (2000 trials)");}
