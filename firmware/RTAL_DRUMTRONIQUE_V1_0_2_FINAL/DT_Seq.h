// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include "DT_SeqCore.h"
#include "DT_KitStore.h"
struct DTSeqView {char name[24];uint32_t revision;uint16_t tempo,mute,solo,externalBpm;uint8_t length, trackLength, trackOverride, direction, chain, swing,var,activeVar,step,cursor,rec,cell[16],slot;DTStepExtra extra;uint8_t locks[24],lockCount,lockFlags[16],selectedCell;uint16_t activeTempo;uint8_t activeSlot,activeSwing;bool cachedPlayback,songMode,songReady; bool patternQueued,patternLoading; uint8_t queuedPattern; uint16_t rollMask; uint8_t rollRate,songOverride;bool multiReady;bool running,external,dirty;};
void dtSeqBegin();void dtSeqService();void dtSeqAudio(uint8_t *out,DTStepHit *locks=nullptr,bool *running=nullptr,DTKitPayload *kit=nullptr,bool *kitActive=nullptr);void dtSeqRealtime(uint8_t b,uint32_t us);void dtSeqClockDisplayTick(uint32_t us);void dtSeqRecord(uint8_t track,uint8_t vel);
void dtSeqView(uint8_t track,uint8_t page,DTSeqView &v);
void dtSeqPlay();void dtSeqStop();void dtSeqSync();void dtSeqVar(uint8_t v);void dtSeqLength();void dtSeqTempo(int d);void dtSeqSwing(int d);void dtSeqRec();void dtSeqCursor(uint8_t s);void dtSeqToggle(uint8_t t,uint8_t s);void dtSeqVelocity(uint8_t t,uint8_t s,int d);void dtSeqAccent(uint8_t t,uint8_t s);void dtSeqMute(uint8_t t);void dtSeqSolo(uint8_t t);void dtSeqCopy();void dtSeqClear();void dtSeqRename(const char *name);
void dtSeqRequest(int op,uint8_t slot); void dtSeqCancelPattern(); void dtSeqRollToggle(uint8_t track); void dtSeqRollRate(); void dtSeqRollClear();void dtSeqStorageStatus(char *out,size_t cap);void dtSeqPreview(uint8_t slot);

struct DTSongView { DTSong song; bool enabled,running,ended,ready,busy,nameDirty; uint8_t pos,repeat,slot,activePattern,activeVar,done,total;int16_t error; bool kitError,queued,external,pendingEdit; uint8_t queueTarget,switchMode,queuedMode; DTSongSettings editSettings; uint8_t activeKit; uint16_t activeBpm; uint8_t activeSwing; char name[24]; };
void dtSeqKitChanged();
void dtSongSwitchMode();
void dtSongView(DTSongView &v); void dtSongEdit(unsigned row,int op,int delta=0); void dtSongRequest(bool save,int target=-1); bool dtSongRename(const char *name); // false: empty name or song I/O in progress
enum DTAdvAction {ADV_PROB,ADV_RATCHET,ADV_DELAY,ADV_LOCK_PARAM,ADV_LOCK_VALUE,ADV_TRACK_LENGTH,ADV_DIRECTION,ADV_CHAIN,ADV_COPY_STEP,ADV_COPY_TRACK,ADV_CLEAR_TRACK,ADV_RANDOM_TRACK};
void dtSeqAdvancedEdit(uint8_t t,uint8_t s,DTAdvAction op,int d=0);

void dtSeqSetLock(uint8_t t,uint8_t s,uint8_t param,int value); // -1 disables; 0..127 raw
void dtSeqClearLocks(uint8_t t,uint8_t s);
// Bulk deletion affects the editor pattern only, including hidden steps.
// param=-1 clears all 24 parameters. Requires STOP and REC OFF.
bool dtSeqClearTrackLocks(uint8_t t,bool allVariations,int param);
bool dtSeqTrackLockCounts(uint8_t t,bool allVariations,uint16_t counts[24]);

// Lightweight MIDI transport snapshot (no GUI/SD calls).
void dtSeqTransportView(bool &running,bool &external,uint16_t &tempo);
bool dtSeqRecordAutomation(uint8_t t,uint8_t param,uint8_t value);
bool dtSeqAutomationArmed();
void dtSeqStartInternal();

void dtSeqPerformanceVar(uint8_t v);
void dtSeqRecallView(uint8_t &pattern,uint8_t &song,bool &songMode,bool &external);
void dtSeqRestoreRecall(bool songMode,bool external);

bool dtSeqAutomationReady();

// Read-only song browser metadata; never loads referenced patterns or changes transport.
struct DTSongPreview { uint8_t slot; bool pending; char text[40]; };
void dtSongPreview(uint8_t slot);
void dtSongPreviewView(DTSongPreview &v);
