#pragma once

#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include "storage/data_types/superblock.h"

enum class MountStatus {
    OK = 0,
    UNINITIALIZED = 1,
    CORRUPTED = 2,
    IO_ERROR = 3
};

class EepromStorage {
 private:
    Eeprom24LC32A eeprom24LC32A;
    Superblock superblock{};
    bool isMounted = false;

    MountStatus validateSuperblock(const Superblock& sb) const;
 public:
    bool Initialize();

    MountStatus mount();
    bool format();
};