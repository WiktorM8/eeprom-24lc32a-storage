#pragma once

#include <cstdint>

enum class EventType: uint8_t {
    BOOT = 0,
    CPU_TEMP = 1,
    CPU_TEMP_WARNING = 2,
    CONFIG_CHANGED = 3,
};