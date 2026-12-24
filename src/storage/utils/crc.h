#pragma once

#include <cstdint>
#include <span>

class Crc {
 private:
 public:
    static uint16_t crc16(std::span<const uint8_t> data);
    static uint8_t crc8(std::span<const uint8_t> data);
};