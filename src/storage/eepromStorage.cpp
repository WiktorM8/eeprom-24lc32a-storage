#include "eepromStorage.h"

#include "config/superblockConfig.h"
#include "config/configblock.h"

#include <cstring>
#include <ctime>

bool EepromStorage::Initialize() {
    if (!eeprom24LC32A.Initialize()) {
        return false;
    }

    return true;
}

MountStatus EepromStorage::validateSuperblock(const Superblock& sb) {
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

MountStatus EepromStorage::validateConfigblock(const ConfigBlock& cb) {
    std::span<const uint8_t> cb_bytes(reinterpret_cast<const uint8_t*>(&cb), sizeof(ConfigBlock) - sizeof(cb.crc));
    if (cb.crc != Crc::crc16(cb_bytes)) {
        return MountStatus::CORRUPTED_CONFIG;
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

    MountStatus status = validateSuperblock(sb);
    if (status != MountStatus::OK) {
        return status;
    }

    ConfigBlock cb{};
    std::span<uint8_t> cb_bytes(reinterpret_cast<uint8_t*>(&cb), sizeof(ConfigBlock));

    if (!eeprom24LC32A.read(cb_bytes, sb.config_offset)) {
        return MountStatus::IO_ERROR;
    }

    status = validateConfigblock(cb);
    if (status != MountStatus::OK) {
        return status;
    }

    superblock = sb;
    configblock = cb;

    if (!scanLogs()) {
        return MountStatus::IO_ERROR;
    }

    isMounted = true;
    
    return MountStatus::OK;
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

    ConfigBlock cb = storage_configblock::getConfiguredConfig();
    std::span<const uint8_t> cb_bytes(reinterpret_cast<const uint8_t*>(&cb), sizeof(ConfigBlock));

    if (!eeprom24LC32A.write(cb_bytes, storage_superblock::kConfigOffset)) {
        return false;
    }

    nextLogSlot = 0;
    nextLogSeq = 0;
    logs.clear();

    return true;
}

bool EepromStorage::formatConfig() {
    isMounted = false;

    ConfigBlock cb = storage_configblock::getConfiguredConfig();
    std::span<const uint8_t> cb_bytes(reinterpret_cast<const uint8_t*>(&cb), sizeof(ConfigBlock));

    if (!eeprom24LC32A.write(cb_bytes, storage_superblock::kConfigOffset)) {
        return false;
    }

    return true;
}

bool EepromStorage::clearLogs() {
    if (!isMounted) return false;

    uint16_t logs_count = superblock.log_size / superblock.log_record_size;
    logs.resize(logs_count);

    std::span<uint8_t> logs_bytes(reinterpret_cast<uint8_t*>(logs.data()), sizeof(LogRecord)*logs_count);
    std::fill(logs_bytes.begin(), logs_bytes.end(), 0xFF);

    if (!eeprom24LC32A.write(logs_bytes, superblock.log_offset)) {
        return false;
    }

    nextLogSlot = 0;
    nextLogSeq = 0;

    return true;
}

std::optional<ConfigBlock> EepromStorage::getConfig() {
    if (!isMounted) {
        return std::nullopt;
    }

    ConfigBlock cb{};
    std::span<uint8_t> cb_bytes(reinterpret_cast<uint8_t*>(&cb), sizeof(ConfigBlock));

    if (!eeprom24LC32A.read(cb_bytes, superblock.config_offset)) {
        return std::nullopt;
    }

    if (validateConfigblock(cb) != MountStatus::OK) {
        isMounted = false;
        return std::nullopt;
    }

    configblock = cb;
    return configblock;
}

bool EepromStorage::saveConfig(ConfigBlock cfg) {
    if (!isMounted) {
        return false;
    }

    cfg.device_name[sizeof(cfg.device_name) - 1] = '\0';

    std::span<const uint8_t> crc_bytes(
        reinterpret_cast<const uint8_t*>(&cfg),
        sizeof(ConfigBlock) - sizeof(cfg.crc)
    );
    cfg.crc = Crc::crc16(crc_bytes);

    std::span<const uint8_t> cb_bytes(reinterpret_cast<const uint8_t*>(&cfg), sizeof(ConfigBlock));
    if (!eeprom24LC32A.write(cb_bytes, superblock.config_offset)) {
        return false;
    }

    configblock = cfg;
    return true;
}

bool EepromStorage::isSeqNewer(uint16_t seqA, uint16_t seqB) {
    if (seqA == seqB) {
        return false;
    }
    if (seqB == storage_superblock::kEmptySeq) {
        return true;
    }
    uint32_t diff = (static_cast<uint32_t>(seqA) + storage_superblock::kSeqMod - seqB)
                    % storage_superblock::kSeqMod;
    return diff < (storage_superblock::kSeqMod / 2);
}

bool EepromStorage::scanLogs() {
    uint16_t logs_count = superblock.log_size / superblock.log_record_size;
    logs.resize(logs_count);

    std::span<uint8_t> logs_bytes(reinterpret_cast<uint8_t*>(logs.data()), sizeof(LogRecord)*logs_count);
    if (!eeprom24LC32A.read(logs_bytes, superblock.log_offset)) {
        return false;
    }

    uint16_t newestSeq = logs[0].seq;
    uint16_t newestSlot = 0;
    bool foundAny = false;

    for (int i = 0; i < logs_count; i++) {
        if (logs[i].seq == storage_superblock::kEmptySeq) {
            continue;
        }

        uint8_t crc = Crc::crc8(
            std::span<const uint8_t>(
                reinterpret_cast<const uint8_t*>(&logs[i]), 
                sizeof(LogRecord) - sizeof(logs[i].crc)
            )
        );
        if (crc != logs[i].crc) {
            continue;
        }

        if (!foundAny || isSeqNewer(logs[i].seq, newestSeq)) {
            newestSeq = logs[i].seq;
            newestSlot = i;
            foundAny = true;
        }
    }

    if (!foundAny) {
        nextLogSeq = 0;
        nextLogSlot = 0;
        return true;
    }

    nextLogSeq = (newestSeq + 1) % storage_superblock::kSeqMod;
    nextLogSlot = (newestSlot + 1) % logs_count;
    return true;
}

bool EepromStorage::appendLog(LogLevel level, EventType type, std::span<const uint8_t> payload, uint32_t timestamp) {
    if (!isMounted) return false;

    if (payload.size() > sizeof(LogRecord::payload)) return false;

    if (configblock.min_log_level > static_cast<uint8_t>(level)) return true;

    LogRecord newLog;

    if (timestamp == 0) {
        timestamp = static_cast<uint32_t>(std::time(nullptr));
    }
    newLog.timestamp = timestamp;

    newLog.seq = nextLogSeq;
    newLog.SetLogLevel(level);
    newLog.SetEventType(type);
    std::copy(payload.begin(), payload.end(), newLog.payload);
    newLog.crc = Crc::crc8(std::span<uint8_t>(reinterpret_cast<uint8_t*>(&newLog), sizeof(LogRecord) - sizeof(newLog.crc)));

    std::span<const uint8_t> newLogBytes(reinterpret_cast<const uint8_t*>(&newLog), sizeof(LogRecord));
    if (!eeprom24LC32A.write(newLogBytes, superblock.log_offset + superblock.log_record_size * nextLogSlot)) {
        return false;
    }

    logs[nextLogSlot] = newLog;

    nextLogSeq = (nextLogSeq + 1) % storage_superblock::kSeqMod;
    nextLogSlot = (nextLogSlot + 1) % (superblock.log_size / superblock.log_record_size);

    return true;
}

std::optional<std::vector<LogRecord>> EepromStorage::readLogs() {
    if (!isMounted) return std::nullopt;

    uint16_t logs_count = superblock.log_size / superblock.log_record_size;
    std::vector<LogRecord> all_logs(logs_count);
    std::span<uint8_t> logs_bytes(reinterpret_cast<uint8_t*>(all_logs.data()), sizeof(LogRecord) * logs_count);

    if (!eeprom24LC32A.read(logs_bytes, superblock.log_offset)) {
        return std::nullopt;
    }

    std::vector<LogRecord> result;

    for (int i = 0; i < logs_count; i++) {
        uint16_t slot = (nextLogSlot + i) % logs_count;

        if (all_logs[slot].seq == storage_superblock::kEmptySeq) {
            continue;
        }

        uint8_t crc = Crc::crc8(
            std::span<const uint8_t>(
                reinterpret_cast<const uint8_t*>(&all_logs[slot]), 
                sizeof(LogRecord) - sizeof(all_logs[slot].crc)
            )
        );
        if (crc != all_logs[slot].crc) {
            continue;
        }

        result.push_back(all_logs[slot]);
    }

    return result;
}

std::optional<Superblock> EepromStorage::getSuperblock() {
    if (!isMounted) {
        return std::nullopt;
    }

    Superblock sb{};
    std::span<uint8_t> sb_bytes(reinterpret_cast<uint8_t*>(&sb), sizeof(Superblock));

    if (!eeprom24LC32A.read(sb_bytes, storage_superblock::kSuperblockOffset)) {
        return std::nullopt;
    }

    if (validateSuperblock(sb) != MountStatus::OK) {
        isMounted = false;
        return std::nullopt;
    }

    superblock = sb;
    return superblock;
}

std::optional<std::array<uint8_t, 4096>> EepromStorage::dumpMemory() {
    return eeprom24LC32A.dumpMemory();
}