#include "cli/eepromCli.h"
#include "storage/eepromStorage.h"

#include <iostream>

int main() {
    EepromStorage storage;
    if (!storage.Initialize()) {
        std::cerr << "Failed to initialize EEPROM 24LC32A.\n";
        return 1;
    }

    EepromCli cli(storage);
    return cli.runInteractive();
}
