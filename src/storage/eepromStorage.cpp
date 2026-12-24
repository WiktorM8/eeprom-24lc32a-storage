#include "eepromStorage.h"

#include "config/superblockConfig.h"
#include "data_types/config_block.h"
#include "data_types/log_record.h"

#include <cstring>

bool EepromStorage::Initialize() {
    if (!eeprom24LC32A.Initialize()) {
        return false;
    }

    return true;
}

MountStatus EepromStorage::validateSuperblock(const Superblock& sb) const {
    if (std::memcmp(sb.magic_bytes, storage_superblock::kMagic, 4) != 0) {
        return MountStatus::CORRUPTED;
    }

    if (sb.version != storage_superblock::kVersion) {
        return MountStatus::CORRUPTED;
    }

    std::span<const uint8_t> sb_bytes(reinterpret_cast<const uint8_t*>(&sb), sizeof(Superblock) - sizeof(sb.crc));
    if (sb.crc != Crc::crc16(sb_bytes)) {
        return MountStatus::CORRUPTED;
    }

    if (sb.page_size != storage_superblock::kPageSize) {
        return MountStatus::CORRUPTED;
    }

    if (sb.total_size == 0 || sb.total_size > storage_superblock::kTotalSize) {
        return MountStatus::CORRUPTED;
    }

    if (sb.config_offset < sizeof(Superblock) || sb.config_size != sizeof(ConfigBlock)) {
        return MountStatus::CORRUPTED;
    }

    if (static_cast<uint32_t>(sb.config_offset) + sb.config_size > sb.total_size) {
        return MountStatus::CORRUPTED;
    }

    if (sb.log_offset < sizeof(Superblock) || sb.log_record_size != sizeof(LogRecord)) {
        return MountStatus::CORRUPTED;
    }

    if (sb.log_size == 0 || ((sb.log_size % sb.log_record_size) != 0)) {
        return MountStatus::CORRUPTED;
    }

    if (static_cast<uint32_t>(sb.log_offset) + sb.log_size > sb.total_size) {
        return MountStatus::CORRUPTED;
    }

    bool config_before_log = (static_cast<uint32_t>(sb.config_offset) + sb.config_size) <= sb.log_offset;
    bool log_before_config = (static_cast<uint32_t>(sb.log_offset) + sb.log_size) <= sb.config_offset;
    if (!config_before_log && !log_before_config) {
        return MountStatus::CORRUPTED;
    }

    return MountStatus::OK;
}

MountStatus EepromStorage::mount() {
    isMounted = false;

    Superblock sb{};
    std::span<uint8_t> sb_bytes(reinterpret_cast<uint8_t*>(&sb), sizeof(Superblock));

    if (!eeprom24LC32A.read(sb_bytes, storage_superblock::kSuperblockOffset)) {
        return MountStatus::IO_ERROR;
    }

    uint8_t empty[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    if (std::memcmp(sb.magic_bytes, empty, 4) == 0) {
        return MountStatus::UNINITIALIZED;
    }

    MountStatus validation = validateSuperblock(sb);
    if (validation == MountStatus::OK) {
        superblock = sb;
        isMounted = true;
        return MountStatus::OK;
    } else {
        return validation;
    }
}

bool EepromStorage::format() {
    isMounted = false;

    if (!eeprom24LC32A.eraseAll()) {
        return false;
    }

    Superblock sb = storage_superblock::getConfiguredSuperblock();
    std::span<const uint8_t> sb_bytes(reinterpret_cast<const uint8_t*>(&sb), sizeof(Superblock));

    if (!eeprom24LC32A.write(sb_bytes, storage_superblock::kSuperblockOffset)) {
        return false;
    }

    return true;
}