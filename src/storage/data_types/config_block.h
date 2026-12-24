#pragma once

#include <cstdint>

#pragma pack(push, 1)

struct ConfigBlock {
    char device_name[16];
    float temp_warn_c;
    uint16_t log_interval_sec;
    uint8_t min_log_level;
    uint8_t reserved[103]{};
    uint16_t crc;
};

#pragma pack(pop)

static_assert(sizeof(ConfigBlock) == 128);