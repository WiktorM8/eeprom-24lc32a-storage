#include <iostream>
#include "drivers/bus/i2c/i2cDriver.h"
#include "drivers/bus/gpio/gpioDriver.h"
#include "config/config.h"
#include <chrono>
#include <thread>

int main(int argc, char* argv[]) {
    I2CDriver i2cDriver = I2CDriver(kI2CBus);
    i2cDriver.Initialize();

    if (i2cDriver.Probe(kI2CEepromAddress)) {
        std::cout << "Jej i2c" << "\n";
    } else {
        std::cout << "Noooo i2c" << "\n";
    }

    GpioDriver gpioDriver = GpioDriver(kGpioChip);
    gpioDriver.Initialize();
    gpioDriver.RegisterPin(kPinWP, Direction::OUTPUT, PinState::HIGH, "WP");
    std::cout << gpioDriver.ReadPin(kPinWP).value_or(PinState::LOW) << "\n";
    gpioDriver.WritePin(kPinWP, PinState::LOW);
    std::cout << gpioDriver.ReadPin(kPinWP).value_or(PinState::LOW) << "\n";
    std::this_thread::sleep_for(std::chrono::seconds(2));
}