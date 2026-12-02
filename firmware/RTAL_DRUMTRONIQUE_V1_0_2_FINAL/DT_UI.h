// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <stdint.h>
void dtUIBegin();
void dtUIRefresh();
void dtSnapshot(uint8_t ch,uint8_t *dst);
uint8_t dtSelected();
uint8_t dtKit();
uint32_t dtRevision();
void dtSelect(uint8_t ch);
void dtTrigger(uint8_t ch);
void dtChangeParam(uint8_t ch,uint8_t p,uint8_t v);
void dtChangeKit(uint8_t k);
