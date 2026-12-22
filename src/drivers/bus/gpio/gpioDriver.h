#pragma once

#include <gpiod.h>
#include <optional>
#include <string>
#include <unordered_map>

enum Direction {
    INPUT,
    OUTPUT
};

enum PinState {
    LOW = 0,
    HIGH = 1
};

struct GpioPin {
    gpiod_line_request* request = nullptr;
    Direction direction = INPUT;
    PinState initial_state = LOW;
    std::string name;
};

class GpioDriver {
 private:
    std::string chip_path;
    gpiod_chip* chip = nullptr;
    std::unordered_map<unsigned int, GpioPin> pins;

 public:
    GpioDriver(std::string chip_path);
    ~GpioDriver();

    bool Initialize();
    bool RegisterPin(unsigned int pin, Direction direction, PinState initial_state = LOW, const std::string& name = "gpio_pin");
    bool WritePin(unsigned int pin, PinState state);
    std::optional<PinState> ReadPin(unsigned int pin);
};