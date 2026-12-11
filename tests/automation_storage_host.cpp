#include "DT_Seq.h"
#include <SD.h>
#include <cassert>
#include <cstdio>
uint32_t mockMicros=0;FakeSD SD{};namespace Board{bool sdReady(){return true;}}
int main(int argc,char **argv){assert(argc==2);SD.root=argv[1];dtSeqBegin();dtSeqRec();dtSeqRec();dtSeqRec();assert(dtSeqAutomationArmed());DTSeqView v{};dtSeqView(0,0,v);assert(v.rec==3);dtSeqPlay();uint8_t hits[10];DTStepHit lock[10];dtSeqAudio(hits,lock);dtSeqView(0,0,v);assert(v.running&&v.step==0);assert(dtSeqRecordAutomation(0,1,0)&&dtSeqRecordAutomation(0,4,127));dtSeqView(0,0,v);assert(v.locks[1]==1&&v.locks[4]==128&&v.dirty);dtSeqRec();assert(!dtSeqAutomationArmed());dtSeqStop();dtSeqRequest(2,127);dtSeqService();dtSeqRequest(1,127);dtSeqService();dtSeqView(0,0,v);assert(v.slot==127&&v.locks[1]==1&&v.locks[4]==128&&!v.dirty);dtSeqPlay();dtSeqAudio(hits,lock);if(hits[0])assert(lock[0].multi[1]==1&&lock[0].multi[4]==128);dtSeqStop();uint8_t p,s;bool mode,ext;dtSeqRecallView(p,s,mode,ext);assert(p==127&&s==255&&!mode&&!ext);dtSeqRestoreRecall(true,true);dtSeqRecallView(p,s,mode,ext);assert(!mode&&ext);puts("PASS: production REC AUTO API, dirty, V3 save/load, lock playback and no recall of nonexistent song");}
