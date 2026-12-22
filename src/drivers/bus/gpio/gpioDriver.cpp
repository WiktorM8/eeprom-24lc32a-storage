#include "gpioDriver.h"

#include <iostream>

GpioDriver::GpioDriver(std::string chip_path) {
    this->chip_path = chip_path;
}

GpioDriver::~GpioDriver() {
    for (auto& [pin, info] : pins) {
        if (info.request) {
            if (info.direction == OUTPUT) {
                gpiod_line_value val = (info.initial_state == HIGH)
                    ? GPIOD_LINE_VALUE_ACTIVE
                    : GPIOD_LINE_VALUE_INACTIVE;
                gpiod_line_request_set_value(info.request, pin, val);
            }
            gpiod_line_request_release(info.request);
        }
    }
    pins.clear();

    if (chip) {
        gpiod_chip_close(chip);
        chip = nullptr;
    }
}

bool GpioDriver::Initialize() {
    chip = gpiod_chip_open(chip_path.c_str());
    if (!chip) {
        std::cerr << "Unable to open gpio chip: " << chip_path << "\n";
        return false;
    }

    return true;
}

bool GpioDriver::RegisterPin(unsigned int pin, Direction direction, PinState initial_state, const std::string& name) {
    if (!chip) {
        std::cerr << "GPIO chip is not initialized\n";
        return false;
    }

    if (pins.contains(pin)) {
        std::cerr << "GPIO pin " << pin << " is already registered\n";
        return false;
    }

    gpiod_line_settings* settings = gpiod_line_settings_new();
    gpiod_line_config* line_cfg = gpiod_line_config_new();
    gpiod_request_config* req_cfg = gpiod_request_config_new();

    if (!settings || !line_cfg || !req_cfg) {
        std::cerr << "Failed to allocate libgpiod config for pin " << pin << "\n";
        if (req_cfg) gpiod_request_config_free(req_cfg);
        if (line_cfg) gpiod_line_config_free(line_cfg);
        if (settings) gpiod_line_settings_free(settings);
        return false;
    }

    gpiod_line_direction gpiod_dir = (direction == OUTPUT)
        ? GPIOD_LINE_DIRECTION_OUTPUT
        : GPIOD_LINE_DIRECTION_INPUT;
    gpiod_line_settings_set_direction(settings, gpiod_dir);

    if (direction == OUTPUT) {
        gpiod_line_value gpiod_val = (initial_state == HIGH)
            ? GPIOD_LINE_VALUE_ACTIVE
            : GPIOD_LINE_VALUE_INACTIVE;
        gpiod_line_settings_set_output_value(settings, gpiod_val);
    }

    gpiod_line_config_add_line_settings(line_cfg, &pin, 1, settings);
    gpiod_request_config_set_consumer(req_cfg, name.c_str());

    gpiod_line_request* request = gpiod_chip_request_lines(chip, req_cfg, line_cfg);

    gpiod_request_config_free(req_cfg);
    gpiod_line_config_free(line_cfg);
    gpiod_line_settings_free(settings);

    if (!request) {
        std::cerr << "Unable to request GPIO pin " << pin << "\n";
        return false;
    }

    pins[pin] = GpioPin{request, direction, initial_state, name};
    return true;
}

bool GpioDriver::WritePin(unsigned int pin, PinState state) {
    auto it = pins.find(pin);
    if (it == pins.end()) {
        std::cerr << "GPIO pin " << pin << " is not registered\n";
        return false;
    }

    if (it->second.direction != OUTPUT) {
        std::cerr << "GPIO pin " << pin << " is not configured as OUTPUT\n";
        return false;
    }

    gpiod_line_value val = (state == HIGH)
        ? GPIOD_LINE_VALUE_ACTIVE
        : GPIOD_LINE_VALUE_INACTIVE;

    int ret = gpiod_line_request_set_value(it->second.request, pin, val);
    if (ret < 0) {
        std::cerr << "Failed to write GPIO pin " << pin << "\n";
        return false;
    }

    return true;
}

std::optional<PinState> GpioDriver::ReadPin(unsigned int pin) {
    auto it = pins.find(pin);
    if (it == pins.end()) {
        std::cerr << "GPIO pin " << pin << " is not registered\n";
        return std::nullopt;
    }

    gpiod_line_value val = gpiod_line_request_get_value(it->second.request, pin);
    if (val == GPIOD_LINE_VALUE_ERROR) {
        std::cerr << "Failed to read GPIO pin " << pin << "\n";
        return std::nullopt;
    }

    return (val == GPIOD_LINE_VALUE_ACTIVE) ? HIGH : LOW;
}