#include "i2cDriver.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

I2CDriver::I2CDriver(std::string bus_path) {
    this->bus_path = bus_path;
}

I2CDriver::~I2CDriver() {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }
}

bool I2CDriver::Initialize() {
    fd = open(bus_path.c_str(), O_RDWR);
    if (fd < 0) {
        std::cerr << "Unable to open I2C bus on " << bus_path << ": " << std::strerror(errno) << "\n";
        return false;
    }

    return true;
}

bool I2CDriver::Probe(uint8_t address) {
    if (fd < 0) {
        return false;
    }

    if (ioctl(fd, I2C_SLAVE, address) < 0) {
        return false;
    }

    uint8_t dummy = 0;
    
    ssize_t bytes_read = read(fd, &dummy, 1);
    return bytes_read == 1;
}