#pragma once
#include <stdint.h>
#include <stddef.h>
struct __attribute__((packed)) DTKitPayload {
  char name[24];
  uint8_t params[10][24];
  uint8_t master;
  uint8_t reserved[7];
};
void dtKitStoreBegin();
void dtKitStoreService();
void dtKitRequestLoad(uint8_t slot);
void dtKitConsole(const char *cmd);
bool dtKitAudioSnapshot(DTKitPayload &out);
bool dtKitAudioApply(const DTKitPayload &in);
bool dtKitInternalPayload(uint8_t slot, DTKitPayload &out);

// Core-0 GUI requests; filesystem access is serviced in Arduino loop only.
void dtKitRequestSave(uint8_t slot);
uint8_t dtKitCurrentSlot();
bool dtKitSDReady();
uint32_t dtKitResultRevision();
int dtKitLastResult(); // 1 success, -1 failed, 0 pending/none

// Nonblocking name lookup: request from GUI, process SD on Core 0 loop.
void dtKitRequestName(uint8_t slot);
uint32_t dtKitNameRevision();
uint8_t dtKitNameSlot();
bool dtKitNameValid();
void dtKitCopyName(char *dst, size_t capacity);
void dtKitCopyCurrentName(char *dst, size_t capacity);

void dtKitRequestRename(const char *name);
uint32_t dtKitCurrentRevision();

// SD fallback and load failure diagnostics.
bool dtKitInternalFallback();
int dtKitLastOperationSlot();
int dtKitLastOperationType(); // 1=LOAD, 2=SAVE

bool dtKitAudioDirty();
void dtKitAudioMarkSaved();
bool dtKitDirty();
