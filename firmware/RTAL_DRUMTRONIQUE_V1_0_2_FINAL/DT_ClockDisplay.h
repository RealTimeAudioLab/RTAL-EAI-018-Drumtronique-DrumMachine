// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <stdint.h>

// Display-only estimator (7/8 IIR, 24 PPQN, 600 ms timeout).
// Design provenance: see CREDITS.md.
// The render/swing clock remains in DTSeqCore, entirely independent.
class DTClockDisplay {
 static constexpr uint32_t timeoutUs=600000, publishUs=250000;
 uint32_t lastUs=0, periodUs=0, publishedUs=0;
 uint16_t displayed=0;
 uint8_t valid=0;
 bool have=false;
 void reset(){have=false;periodUs=0;valid=0;displayed=0;}
public:
 void tick(uint32_t us){
  if(have){
   const uint32_t d=us-lastUs;
   if(d>=timeoutUs)reset();
   else if(d>=7000 && d<=65000){
    periodUs=periodUs?(periodUs*7+d+4)/8:d;
    if(valid<4)++valid;
   }
  }
  lastUs=us;have=true;
 }
 // Zero means WAIT, not the internal tempo. Call under display mutex.
 uint16_t bpm(uint32_t now){
  if(!have)return 0;
  if((uint32_t)(now-lastUs)>=timeoutUs){reset();return 0;}
  if(valid<4||!periodUs)return 0;
  if(displayed && (uint32_t)(now-publishedUs)<publishUs)return displayed;
  // BPM*100, rounded, then round again for the integer display.
  // 2,500,000 us/minute per MIDI tick, 24 PPQN. Fits uint32_t.
  const uint32_t bpm100=(250000000u+periodUs/2)/periodUs;
  const uint16_t rounded=(bpm100+50)/100;
  // Schmitt-style dead band: a new integer is shown only after a
  // difference of >=0.75 BPM from the currently displayed value.
  const int32_t diff=(int32_t)bpm100-(int32_t)displayed*100;
  if(!displayed||diff>=75||diff<=-75)displayed=rounded;
  publishedUs=now;
  return displayed;
 }
};
