#include <iostream>
#include "drivers/bus/i2c/i2cDriver.h"
#include "drivers/bus/gpio/gpioDriver.h"
#include <chrono>
#include <thread>

int main(int argc, char* argv[]) {
    I2CDriver i2cDriver = I2CDriver("/dev/i2c-1");
    i2cDriver.Initialize();

    if (i2cDriver.Probe(0x50)) {
        std::cout << "Jej i2c" << "\n";
    } else {
        std::cout << "Noooo i2c" << "\n";
    }

    GpioDriver gpioDriver = GpioDriver("/dev/gpiochip0");
    gpioDriver.Initialize();
    gpioDriver.RegisterPin(17, Direction::OUTPUT, PinState::HIGH, "WP");
    std::cout << gpioDriver.ReadPin(17).value_or(PinState::LOW) << "\n";
    gpioDriver.WritePin(17, PinState::LOW);
    std::cout << gpioDriver.ReadPin(17).value_or(PinState::LOW) << "\n";
    std::this_thread::sleep_for(std::chrono::seconds(2));
}