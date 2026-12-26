#pragma once

#include "../data_types/config_block.h"
#include "../utils/crc.h"
#include <cstdint>
#include <algorithm>

namespace storage_configblock {
    inline constexpr char kDeviceName[16] = "Eeprom-config";
    inline constexpr float kTempWarnC = 45.0;
    inline constexpr uint16_t kLogIntervalSec = 1800;
    inline constexpr uint8_t kMinLogLevel = 0;

    inline ConfigBlock getConfiguredConfig() {
        ConfigBlock config;
        std::copy(std::begin(kDeviceName), std::end(kDeviceName), config.device_name);
        config.temp_warn_c = kTempWarnC;
        config.log_interval_sec = kLogIntervalSec;
        config.min_log_level = kMinLogLevel;

        std::span<const uint8_t> cb_bytes(
            reinterpret_cast<const uint8_t*>(&config), 
            sizeof(ConfigBlock) - sizeof(config.crc)
        );

        config.crc = Crc::crc16(cb_bytes);

        return config;
    }
}