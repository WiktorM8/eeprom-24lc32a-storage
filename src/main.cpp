#include "storage/eepromStorage.h"
#include "drivers/device/eeprom24LC32A/eeprom24LC32A.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <span>

int main(int argc, char* argv[]) {
    EepromStorage storage;
    if (!storage.Initialize()) {
        return 1;
    }

    std::cout << "Mounted: " << static_cast<int>(storage.mount()) << "\n";

    storage.appendLog(LogLevel::INFO, EventType::BOOT);

    for (int i = 0; i < 10; i++) {
        int randomNum = rand() % 1001;
        float value = randomNum / 10.0;

        storage.appendLog(LogLevel::DEBUG, EventType::CPU_TEMP, std::span<uint8_t>(reinterpret_cast<uint8_t*>(&value), sizeof(float)));
    }

    auto logs_opt = storage.readLogs();
    if (logs_opt.has_value()) {
        auto logs = logs_opt.value();

        for (LogRecord log : logs) {
            std::cout << log.seq << ", " << 
                static_cast<int>(log.GetLogLevel()) << ", " << static_cast<int>(log.GetEventType()) << ", " 
                << reinterpret_cast<long*>(&log.payload) << ", " << log.crc << "\n";
        }
    }

    Eeprom24LC32A eeprom;
    eeprom.Initialize();

    auto data_opt = eeprom.dumpMemory();
    std::array<uint8_t, 4096> data = data_opt.value();

    int counter = 0;
    for (uint8_t byte : data) {
        std::cout << std::hex << static_cast<int>(byte) << std::dec << " ";
        if (counter >= 15) std::cout << "\n";
        counter++;
        counter %= 16;
    }
}