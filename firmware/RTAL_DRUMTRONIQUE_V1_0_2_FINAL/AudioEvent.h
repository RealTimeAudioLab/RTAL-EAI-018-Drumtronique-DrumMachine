// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE — see CREDITS.md and LICENSE.
#pragma once
#include <stdint.h>
// Defined in a header so Arduino-generated function prototypes can see the type.
struct AudioEvent { uint8_t type, a, b, value; uint32_t token; };
