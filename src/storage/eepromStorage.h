#pragma once

#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include "storage/data_types/config_block.h"
#include "storage/data_types/superblock.h"

#include <optional>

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
    bool isMounted = false;

    MountStatus validateSuperblock(const Superblock& sb) const;
    MountStatus validateConfigblock(const ConfigBlock& cb) const;
 public:
    bool Initialize();

    MountStatus mount();
    bool format();
    bool formatConfig();

    std::optional<ConfigBlock> getConfig();
    bool saveConfig(ConfigBlock cfg);
};