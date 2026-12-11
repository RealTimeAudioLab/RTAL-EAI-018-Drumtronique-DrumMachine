#pragma once
#include <stdint.h>
#include <stddef.h>
#include <mutex>
extern uint32_t mockMicros;
inline uint32_t micros(){return mockMicros;}
using portMUX_TYPE=std::recursive_mutex;
#define portMUX_INITIALIZER_UNLOCKED {}
#define portENTER_CRITICAL(x) (x)->lock()
#define portEXIT_CRITICAL(x) (x)->unlock()

inline uint32_t millis(){return micros()/1000u;}
