#pragma once
#include <string>
#include <cstdint>

static constexpr std::string kI2CBus = "/dev/i2c-1";
static constexpr uint8_t kI2CEepromAddress = 0x50;
static constexpr std::string kGpioChip = "/dev/gpiochip0";
static constexpr unsigned kPinWP = 17;