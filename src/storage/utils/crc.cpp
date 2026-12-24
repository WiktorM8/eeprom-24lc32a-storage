#include "crc.h"

namespace {
    static constexpr uint16_t kPoly16 = 0x1021;
    static constexpr uint16_t kInit16 = 0xFFFF;
    static constexpr uint8_t kPoly8 = 0x07;
    static constexpr uint8_t kInit8 = 0x00;
}

uint16_t Crc::crc16(std::span<const uint8_t> data) {
    uint16_t crc = kInit16;
    for (uint8_t byte : data) {
        crc ^= (static_cast<uint16_t>(byte) << 8);

        for (int i = 0; i < 8; i++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ kPoly16;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

uint8_t Crc::crc8(std::span<const uint8_t> data) {
    uint8_t crc = kInit8;
    for (uint8_t byte : data) {
        crc ^= byte;

        for (int i = 0; i < 8; i++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ kPoly8;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}