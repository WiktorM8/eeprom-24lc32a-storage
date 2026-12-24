#pragma once

#include "event_types.h"
#include <cstdint>

#pragma pack(push, 1)

enum class LogLevel: uint8_t {
    DEBUG = 0,
    INFO = 1,
    WARNING = 2,
    ERROR = 3,
    CRITICAL = 4
};

struct LogRecord {
    uint32_t timestamp = 0;
    uint16_t seq = 0;
    uint8_t meta = 0;
    uint8_t payload[8]{};
    uint8_t crc = 0;

    bool SetEventType(EventType eventType) {
        if (static_cast<uint8_t>(eventType) > 31) {
            return false;
        }
        meta = static_cast<uint8_t>((meta & 0b00000111) | ((static_cast<uint8_t>(eventType) << 3) & 0b11111000));
        return true;
    }
    EventType GetEventType() const {
        return static_cast<EventType>((meta >> 3) & 0x1F);
    }
    bool SetLogLevel(LogLevel level) {
        if (static_cast<uint8_t>(level) > 7) {
            return false;
        }
        meta = static_cast<uint8_t>((meta & 0b11111000) | (static_cast<uint8_t>(level) & 0x07));
        return true;
    }
    LogLevel GetLogLevel() const {
        return static_cast<LogLevel>(meta & 0x07);
    }
    bool SetMeta(EventType type, LogLevel level) {
        if (!SetEventType(type)) {
            return false;
        }
        if (!SetLogLevel(level)) {
            return false;
        }
        return true;
    }
};

#pragma pack(pop)

static_assert(sizeof(LogRecord) == 16);