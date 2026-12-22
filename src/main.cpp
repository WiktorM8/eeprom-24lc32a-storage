#include <iostream>
#include "drivers/bus/i2c/i2cDriver.h"

//bool probe_gpio_wp(const char* chip_path, unsigned int wp_pin) {
//    gpiod_chip* chip = gpiod_chip_open(chip_path);
//    if (!chip) {
//        std::cerr << "[GPIO] Nie mozna otworzyc " << chip_path << "\n";
//        return false;
//    }
//
//    gpiod_line_settings* settings = gpiod_line_settings_new();
//    gpiod_line_config* line_cfg = gpiod_line_config_new();
//    gpiod_request_config* req_cfg = gpiod_request_config_new();
//
//    if (!settings || !line_cfg || !req_cfg) {
//        std::cerr << "[GPIO] Blad alokacji konfiguracji libgpiod\n";
//        if (req_cfg) gpiod_request_config_free(req_cfg);
//        if (line_cfg) gpiod_line_config_free(line_cfg);
//        if (settings) gpiod_line_settings_free(settings);
//        gpiod_chip_close(chip);
//        return false;
//    }
//
//    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
//    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_ACTIVE);
//    gpiod_line_config_add_line_settings(line_cfg, &wp_pin, 1, settings);
//    gpiod_request_config_set_consumer(req_cfg, "eeprom_wp_test");
//
//    gpiod_line_request* request = gpiod_chip_request_lines(chip, req_cfg, line_cfg);
//    if (!request) {
//        std::cerr << "[GPIO] Nie mozna przejac linii GPIO" << wp_pin << "\n";
//        gpiod_request_config_free(req_cfg);
//        gpiod_line_config_free(line_cfg);
//        gpiod_line_settings_free(settings);
//        gpiod_chip_close(chip);
//        return false;
//    }
//
//    std::cout << "[GPIO] OK - " << chip_path << " linia GPIO" << wp_pin
//              << " ustawiona jako wyjscie (WP=1)\n";
//
//    gpiod_line_request_release(request);
//    gpiod_request_config_free(req_cfg);
//    gpiod_line_config_free(line_cfg);
//    gpiod_line_settings_free(settings);
//    gpiod_chip_close(chip);
//    return true;
//}

int main(int argc, char* argv[]) {
    I2CDriver i2cDriver = I2CDriver("/dev/i2c-1");
    i2cDriver.Initialize();

    if (i2cDriver.Probe(0x50)) {
        std::cout << "Jej";
    } else {
        std::cout << "Noooo";
    }
}