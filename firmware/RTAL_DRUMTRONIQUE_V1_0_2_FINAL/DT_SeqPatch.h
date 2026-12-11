// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
// Audio-owned cache of the actual effective 24-byte patch, not lock metadata.
static DTStepHit appliedLock[DRUM_NCH]{};
static bool appliedSongBase[DRUM_NCH]{},appliedLockActive[DRUM_NCH]{};
static drum_patch_t effectivePatch[DRUM_NCH]{};
static bool effectiveValid[DRUM_NCH]{};
static uint32_t patchUpdates=0;
static void applyEffectivePatch(unsigned ch,const drum_patch_t &p){
 if(!effectiveValid[ch]||memcmp(&effectivePatch[ch],&p,sizeof(p))){drum_set_patch(ch,&p);effectivePatch[ch]=p;effectiveValid[ch]=true;++patchUpdates;}
}
static void setBasePatch(unsigned ch){applyEffectivePatch(ch,patches[ch]);appliedLock[ch]={};appliedLockActive[ch]=false;appliedSongBase[ch]=false;}
static void setHitPatch(unsigned ch,DTStepHit lock,const uint8_t *songBase=nullptr){
 if(lock.param>24||lock.value>127){lock.param=0;lock.value=0;}
 if(lock.param&&!lock.multi[lock.param-1])lock.multi[lock.param-1]=lock.value+1;
 lock.param=lock.value=0;
 // Fast path: normal notes after restoration need no parameter math or patch copy.
 if(!songBase&&!lock.active()){if(appliedLockActive[ch])setBasePatch(ch);return;}
 if(!songBase&&!appliedSongBase[ch]&&!memcmp(&appliedLock[ch],&lock,sizeof(lock)))return;
 drum_patch_t temp=patches[ch];if(songBase)memcpy(temp.p,songBase,24);
 for(unsigned i=0;i<24;i++)if(lock.multi[i]&&lock.multi[i]<=128)temp.p[i]=lock.multi[i]-1;
 applyEffectivePatch(ch,temp);appliedLock[ch]=lock;appliedLockActive[ch]=true;appliedSongBase[ch]=songBase!=nullptr;
}
