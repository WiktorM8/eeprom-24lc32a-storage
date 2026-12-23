#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include <iostream>
#include <chrono>
#include <thread>

int main(int argc, char* argv[]) {
    Eeprom24LC32A eeprom;
    eeprom.Initialize();

    uint8_t data_to_write[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    if (eeprom.write(data_to_write, 30)) {
        std::cout << "============== Zapisano dane ===================\n";
    }

    uint8_t buffer[6];
    if (eeprom.read(buffer, 30)) {
        std::cout << "============== Odczytano dane ===================\n";
        for (uint8_t val : buffer) {
            std::cout << std::hex << static_cast<int>(val) << std::dec << " ";
        }
        std::cout << "\n";
    }

    auto data_opt = eeprom.dumpMemory();
    std::array<uint8_t, 4096> data = data_opt.value();

    int counter = 0;
    for (uint8_t byte : data) {
        std::cout << static_cast<int>(byte) << " ";
        if (counter >= 15) std::cout << "\n";
        counter++;
        counter %= 16;
    }
}