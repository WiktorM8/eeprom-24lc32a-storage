#pragma once

#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include "storage/data_types/config_block.h"
#include "storage/data_types/superblock.h"
#include "storage/data_types/log_record.h"

#include <array>
#include <optional>
#include <vector>

enum class MountStatus {
    OK = 0,
    UNINITIALIZED = 1,
    CORRUPTED = 2,
    CORRUPTED_CONFIG = 3,
    IO_ERROR = 4
};

class EepromStorage {
 private:
    Eeprom24LC32A eeprom24LC32A;
    Superblock superblock{};
    ConfigBlock configblock{};
    std::vector<LogRecord> logs;
    bool isMounted = false;

    uint16_t nextLogSlot = 0;
    uint16_t nextLogSeq = 0;

    bool scanLogs();
 public:
    bool Initialize();

    MountStatus mount();
    bool format();
    bool formatConfig();
    bool clearLogs();
    bool appendLog(LogLevel level, EventType type, std::span<const uint8_t> payload = {}, uint32_t timestamp = 0);
    std::optional<std::vector<LogRecord>> readLogs();

    std::optional<Superblock> getSuperblock();
    std::optional<ConfigBlock> getConfig();
    bool saveConfig(ConfigBlock cfg);
    std::optional<std::array<uint8_t, 4096>> dumpMemory();

    static MountStatus validateSuperblock(const Superblock& sb);
    static MountStatus validateConfigblock(const ConfigBlock& cb);
    static bool isSeqNewer(uint16_t seqA, uint16_t seqB);
};