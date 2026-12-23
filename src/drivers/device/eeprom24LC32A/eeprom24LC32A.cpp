#include "eeprom24LC32A.h"
#include "config/config.h"
#include <algorithm>
#include <vector>
#include <chrono>
#include <thread>
#include <iostream>

namespace {
    static constexpr uint16_t kMemorySize = 4096;
    static constexpr size_t kPageSize = 32;
    static constexpr int kWaitMicroseconds = 500;
    static constexpr int kMaxWaitRetries = 25; // margin 2.5 times maximum catalog note value
    static constexpr uint8_t kEmptyValue = 0xFF;
}

Eeprom24LC32A::Eeprom24LC32A()
    : i2cAddress(kI2CEepromAddress),
      gpioPinWP(kPinWP),
      i2cDriver(kI2CBus),
      gpioDriver(kGpioChip) {}

bool Eeprom24LC32A::Initialize() {
    if (!i2cDriver.Initialize()) {
        return false;
    }

    if (!i2cDriver.Probe(i2cAddress)) {
        return false;
    }

    if (!gpioDriver.Initialize()) {
        return false;
    }

    if (!gpioDriver.RegisterPin(gpioPinWP, Direction::OUTPUT, PinState::HIGH, "WP")) {
        return false;
    }

    return true;
}

bool Eeprom24LC32A::prepareAddress(std::span<uint8_t> tx, uint16_t address) {
    if (address > 0x0FFF) {
        return false;
    }

    if (tx.size() < 2) {
        return false;
    }

    tx.data()[0] = (address >> 8) & 0xFF;
    tx.data()[1] = address & 0xFF;

    return true;
}

bool Eeprom24LC32A::setHead(uint16_t address) {
    uint8_t tx[2];
    if (!prepareAddress(tx, address)) {
        return false;
    }

    if (!i2cDriver.Write(i2cAddress, tx)) {
        return false;
    }

    head = address;

    return true;
}

bool Eeprom24LC32A::read(std::span<uint8_t> buffer, uint16_t address) {
    if (address + buffer.size() > kMemorySize) {
        return false;
    }

    uint8_t tx[2];
    if (!prepareAddress(tx, address)) {
        return false;
    }

    if (buffer.empty()) return true;

    if (!i2cDriver.WriteRead(i2cAddress, tx, buffer)) {
        return false;
    }

    head = address + buffer.size();
    head = head % kMemorySize;

    return true;
}

bool Eeprom24LC32A::read(std::span<uint8_t> buffer) {
    if (!read(buffer, head)) {
        return false;
    }

    return true;
}

std::optional<std::array<uint8_t, 4096>> Eeprom24LC32A::dumpMemory() {
    std::array<uint8_t, 4096> rx;

    if(!read(rx, 0x0000)) {
        return std::nullopt;
    }

    head = 0;

    return rx;
}

bool Eeprom24LC32A::waitForWrite() {
    int retries = 0;

    while (!i2cDriver.Probe(i2cAddress)) {
        ++retries;
        if (retries >= kMaxWaitRetries) {
            return false;
        }

        std::this_thread::sleep_for(std::chrono::microseconds(kWaitMicroseconds));
    }

    return true;
}

bool Eeprom24LC32A::writeChunk(std::span<const uint8_t> data, uint16_t address) {
    size_t page_offset = address % kPageSize;
    size_t max_bytes_to_write = kPageSize - page_offset;

    if (data.size() > max_bytes_to_write) {
        return false;
    }

    uint8_t current[kPageSize];
    if (read(std::span(current, data.size()), address) &&
        std::equal(data.begin(), data.end(), current)) {
        return true;
    }

    uint8_t tx[2 + kPageSize];
    if (!prepareAddress(tx, address)) {
        return false;
    }

    std::copy(data.begin(), data.end(), tx + 2);

    // Enabling writing
    gpioDriver.WritePin(gpioPinWP, PinState::LOW);

    std::span<const uint8_t> tx_span(tx, 2 + data.size());
    if (!i2cDriver.Write(i2cAddress, tx_span)) {
        // Disabling writing
        gpioDriver.WritePin(gpioPinWP, PinState::HIGH);

        return false;
    }

    head = (address + data.size()) % kMemorySize;

    if (!waitForWrite()) {
        std::cerr << "Maximum number of retries reached while waiting for write to eeprom 24lc32a" << "\n";

        // Disabling writing
        gpioDriver.WritePin(gpioPinWP, PinState::HIGH);

        return false;
    }

    // Disabling writing
    gpioDriver.WritePin(gpioPinWP, PinState::HIGH);

    return true;
}

bool Eeprom24LC32A::write(std::span<const uint8_t> data, uint16_t address) {
    if (address + data.size() > kMemorySize) {
        return false;
    }
    if (data.empty()) {
        return true;
    }

    size_t data_offset = 0;
    size_t remaining = data.size();

    while (remaining > 0) {
        uint16_t current_address = address + data_offset;
        
        size_t page_offset = current_address % kPageSize;
        size_t max_bytes_to_write = kPageSize - page_offset;

        size_t bytes_to_write = std::min(max_bytes_to_write, remaining);

        if (!writeChunk(data.subspan(data_offset, bytes_to_write), current_address)) {
            return false;
        }

        data_offset += bytes_to_write;
        remaining -= bytes_to_write;
    }

    return true;
}

bool Eeprom24LC32A::write(std::span<const uint8_t> data) {
    if (!write(data, head)) {
        return false;
    }

    return true;
}

bool Eeprom24LC32A::eraseAll() {
    uint8_t fill = kEmptyValue;
    std::array<uint8_t, kMemorySize> empty;
    empty.fill(fill);

    return write(empty, 0x0000);
}