// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
// Included after the original drum.c and patch adapter. Audio task only.
static void dtSilenceDrums(bool hard){
 for(unsigned ch=0;ch<DRUM_NCH;ch++){
  // Cancel a not-yet-rendered manual trigger. CC123 lets current tails decay.
  drum_v[ch].seen=drum_req[ch].seq;
  if(hard){drum_v[ch].on=0;drum_v[ch].kill=0;setBasePatch(ch);}
 }
 if(hard)drum_lim=32768;
}
