// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <Arduino.h>
#include <lvgl.h>

namespace Board {
    bool begin();
    bool showSplashRGB565(const uint16_t *pixels, uint16_t width, uint16_t height);
    void serviceLVGL();
    bool sdReady();
    bool retrySD(uint32_t speedHz);
    bool touchPressed();
    bool touchPosition(int16_t &x,int16_t &y); // most recent GT911 physical point
    uint32_t touchLastChangeMs();
    // temporarily quarantine LVGL touch until the panel has been
    // physically released and stable for settleMs. Prevents modal CLOSE
    // gestures from falling through onto MAIN controls underneath.
    void suppressTouchUntilReleased(uint32_t settleMs = 90);
    uint32_t guiFrameCount();
    uint32_t guiFlushCount();
    uint64_t guiPixelCount();
}

