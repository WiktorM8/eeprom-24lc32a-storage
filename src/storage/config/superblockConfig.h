#pragma once

#include "../data_types/superblock.h"
#include "../utils/crc.h"

namespace storage_superblock {
    inline constexpr char kMagic[4] = {'W', 'I', 'M', 'U'};
    inline constexpr uint8_t kVersion = 1;
    inline constexpr uint8_t kDefaultFlags = 0x00;

    inline constexpr uint16_t kPageSize = 32;
    inline constexpr uint16_t kTotalSize = 4096;

    inline constexpr uint16_t kSuperblockOffset = 0x0000;
    inline constexpr uint16_t kConfigOffset = 0x0020;
    inline constexpr uint16_t kConfigSize = 128;
    inline constexpr uint16_t kLogOffset = 0x00A0;
    inline constexpr uint16_t kLogSize = 3936;
    inline constexpr uint16_t kLogRecordSize = 16;

    inline constexpr uint16_t kMaxLogRecords = kLogSize / kLogRecordSize;
    inline constexpr uint16_t kEmptySeq = 0xFFFF;
    inline constexpr uint16_t kSeqMod = 65535;

    inline Superblock getConfiguredSuperblock() {
        Superblock superblock;
        superblock.magic_bytes[0] = storage_superblock::kMagic[0];
        superblock.magic_bytes[1] = storage_superblock::kMagic[1];
        superblock.magic_bytes[2] = storage_superblock::kMagic[2];
        superblock.magic_bytes[3] = storage_superblock::kMagic[3];
        superblock.version = storage_superblock::kVersion;
        superblock.flags = storage_superblock::kDefaultFlags;
        superblock.page_size = storage_superblock::kPageSize;
        superblock.total_size = storage_superblock::kTotalSize;
        superblock.config_offset = storage_superblock::kConfigOffset;
        superblock.config_size = storage_superblock::kConfigSize;
        superblock.log_offset = storage_superblock::kLogOffset;
        superblock.log_size = storage_superblock::kLogSize;
        superblock.log_record_size = storage_superblock::kLogRecordSize;

        std::span<const uint8_t> sb_bytes(
            reinterpret_cast<const uint8_t*>(&superblock), 
            sizeof(Superblock) - sizeof(superblock.crc)
        );

        superblock.crc = Crc::crc16(sb_bytes);

        return superblock;
    }
}

static_assert(storage_superblock::kConfigOffset + storage_superblock::kConfigSize == storage_superblock::kLogOffset);
static_assert(storage_superblock::kLogOffset + storage_superblock::kLogSize == storage_superblock::kTotalSize);
static_assert(storage_superblock::kConfigSize % storage_superblock::kPageSize == 0);
static_assert(storage_superblock::kLogSize % storage_superblock::kLogRecordSize == 0);
static_assert(storage_superblock::kPageSize % storage_superblock::kLogRecordSize == 0);