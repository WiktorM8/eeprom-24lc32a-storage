#include "i2cDriver.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <linux/i2c.h>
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

bool I2CDriver::Write(uint8_t address, std::span<const uint8_t> data) {
    if (fd < 0) {
        return false;
    }

    if (ioctl(fd, I2C_SLAVE, address) < 0) {
        return false;
    }

    if (data.empty()) {
        return true;
    }

    ssize_t bytes_written = write(fd, data.data(), data.size());
    if (bytes_written < 0) {
        return false;
    }
    if (static_cast<size_t>(bytes_written) != data.size()) {
        return false;
    }

    return true;
}

bool I2CDriver::Read(uint8_t address, std::span<uint8_t> buffer) {
    if (fd < 0) {
        return false;
    }

    if (ioctl(fd, I2C_SLAVE, address) < 0) {
        return false;
    }

    if (buffer.empty()) {
        return true;
    }

    ssize_t bytes_read = read(fd, buffer.data(), buffer.size());
    if (bytes_read < 0) {
        return false;
    }
    if (static_cast<size_t>(bytes_read) != buffer.size()) {
        return false;
    }

    return true;
}

bool I2CDriver::WriteRead(uint8_t address, std::span<const uint8_t> tx, std::span<uint8_t> rx) {
    if (fd < 0) {
        return false;
    }

    if (tx.empty() || rx.empty()) {
        return false;
    }

    struct i2c_msg msgs[2];
    // Write message
    msgs[0].addr = address;
    msgs[0].flags = 0; // write
    msgs[0].len = static_cast<uint16_t>(tx.size());
    msgs[0].buf = const_cast<uint8_t*>(tx.data());

    // Read message
    msgs[1].addr = address;
    msgs[1].flags = I2C_M_RD;
    msgs[1].len = static_cast<uint16_t>(rx.size());
    msgs[1].buf = rx.data();

    struct i2c_rdwr_ioctl_data data;
    data.msgs = msgs;
    data.nmsgs = 2;

    if (ioctl(fd, I2C_RDWR, &data) != 2) {
        return false;
    }

    return true;
}