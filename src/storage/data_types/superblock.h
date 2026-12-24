#pragma once

#include <cstdint>

#pragma pack(push, 1)

struct Superblock {
    char magic_bytes[4];
    uint8_t version;
    uint8_t flags;
    uint16_t page_size;
    uint16_t total_size;
    uint16_t config_offset;
    uint16_t config_size;
    uint16_t log_offset;
    uint16_t log_size;
    uint16_t log_record_size;
    uint8_t reserved[10]{};
    uint16_t crc;
};

#pragma pack(pop)

static_assert(sizeof(Superblock) == 32);
