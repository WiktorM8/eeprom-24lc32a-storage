#pragma once

#include <cstdint>
#include <string>
#include <span>

class I2CDriver {
 private:
  std::string bus_path;
  int fd = -1;
 public:
  I2CDriver(std::string bus_path);
  ~I2CDriver();

  bool Initialize();
  bool Probe(uint8_t address);

  bool Write(uint8_t address, std::span<const uint8_t> data);
  bool Read(uint8_t address, std::span<uint8_t> buffer);
  bool WriteRead(uint8_t address, std::span<const uint8_t> tx, std::span<uint8_t> rx);
};