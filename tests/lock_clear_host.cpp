#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0;FakeSD SD{};namespace Board{bool sdReady(){return true;}}
static DTSeqView view(unsigned t=0){DTSeqView v{};dtSeqView(t,0,v);return v;}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();
 // Record real automation on two BD steps via the production interface.
 dtSeqRec();dtSeqRec();dtSeqRec();dtSeqPlay();uint8_t hits[10];DTStepHit locks[10];dtSeqAudio(hits,locks);assert(view().step==0);
 assert(dtSeqRecordAutomation(0,1,12));assert(dtSeqRecordAutomation(0,6,77));
 for(unsigned i=0;i<10000&&view().step!=4;i++)dtSeqAudio(hits,locks);assert(view().step==4);assert(dtSeqRecordAutomation(0,1,100));
 assert(!dtSeqClearTrackLocks(0,true,-1));dtSeqRec();dtSeqStop();
 dtSeqCursor(0);assert(view().locks[1]==13);dtSeqSetLock(0,0,1,-1);assert(!view().locks[1]&&view().locks[6]==78);
 dtSeqCursor(4);assert(view().locks[1]==101);dtSeqClearLocks(0,4);assert(!view().locks[1]);dtSeqCursor(0);assert(view().locks[6]==78);
 // Populate multiple steps, both V2 and V3 locks, including hidden steps.
 dtSeqSetLock(0,0,1,0);dtSeqSetLock(0,4,1,127);dtSeqAdvancedEdit(0,4,ADV_LOCK_PARAM,2);dtSeqAdvancedEdit(0,4,ADV_LOCK_VALUE,33);
 dtSeqSetLock(1,0,1,88);dtSeqLength();dtSeqSetLock(0,20,1,55);dtSeqLength();dtSeqLength(); // back to 16, hidden lock
 auto original=view();dtSeqVar(1);dtSeqSetLock(0,0,1,66);dtSeqSetLock(0,0,6,42);dtSeqVar(0);
 uint16_t counts[24];assert(dtSeqTrackLockCounts(0,false,counts)&&counts[1]==3&&counts[6]==1);assert(dtSeqTrackLockCounts(0,true,counts)&&counts[1]==4&&counts[6]==2);
 assert(dtSeqClearTrackLocks(0,false,1));assert(dtSeqTrackLockCounts(0,false,counts)&&counts[1]==0&&counts[6]==1);assert(dtSeqTrackLockCounts(0,true,counts)&&counts[1]==1);
 assert(view().locks[6]==78);assert(view(1).locks[1]==89);assert(!memcmp(original.cell,view().cell,16));
 assert(dtSeqClearTrackLocks(0,true,-1));assert(dtSeqTrackLockCounts(0,true,counts));for(auto c:counts)assert(!c);assert(view(1).locks[1]==89);assert(!memcmp(original.cell,view().cell,16));
 dtSeqRequest(2,127);dtSeqService();dtSeqRequest(1,127);dtSeqService();assert(view().slot==127&&!view().dirty);assert(dtSeqTrackLockCounts(0,true,counts));for(auto c:counts)assert(!c);assert(view(1).locks[1]==89);
 dtSeqPlay();unsigned bd=0;for(unsigned i=0;i<12000;i++){dtSeqAudio(hits,locks);if(hits[0]){bd++;assert(!locks[0].active());}}assert(bd>4);dtSeqStop();
 puts("PASS: recorded multi-step FREQ, single-step OFF/CLEAR, track and A-D clear, hidden/V2 locks, other locks/notes preserved, STOP guard, save/load and unlocked playback");}
