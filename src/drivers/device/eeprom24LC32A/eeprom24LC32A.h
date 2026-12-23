#pragma once

#include "../../bus/i2c/i2cDriver.h"
#include "../../bus/gpio/gpioDriver.h"

#include <array>

class Eeprom24LC32A {
 private:
    uint8_t i2cAddress = 0x50;
    uint8_t gpioPinWP = 0;
   
    I2CDriver i2cDriver;
    GpioDriver gpioDriver;

    uint16_t head = 0x00;

    bool prepareAddress(std::span<uint8_t> tx, uint16_t address);
    bool waitForWrite();
    bool writeChunk(std::span<const uint8_t> data, uint16_t address);
 public:
    Eeprom24LC32A();
      
    bool Initialize();
    bool setHead(uint16_t address);
    bool read(std::span<uint8_t> buffer, uint16_t address);
    bool read(std::span<uint8_t> buffer);
    std::optional<std::array<uint8_t, 4096>> dumpMemory();
    bool write(std::span<const uint8_t> data, uint16_t address);
    bool write(std::span<const uint8_t> data);
    bool eraseAll();
};