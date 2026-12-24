#include "storage/eepromStorage.h"
#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include <iostream>
#include <chrono>
#include <thread>

int main(int argc, char* argv[]) {
    //EepromStorage storage;
    //if (!storage.Initialize()) {
    //    return 1;
    //}
//
    //std::cout << static_cast<int>(storage.mount()) << "\n";
//
    //if (!storage.format()) {
    //    return 1;
    //}
//
    //std::cout << static_cast<int>(storage.mount()) << "\n";

    Eeprom24LC32A eeprom;
    eeprom.Initialize();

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