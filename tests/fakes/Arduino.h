#pragma once
#include <algorithm>
#include <stddef.h>
#include <stdint.h>
extern uint32_t mockClock;
inline uint32_t millis() { return mockClock; }
