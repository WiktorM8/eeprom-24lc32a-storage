#pragma once

#include <cstdint>
#include <string>

class I2CDriver {
 private:
   std::string bus_path;
   int fd = -1;
 public:
   I2CDriver(std::string bus_path);
   ~I2CDriver();

   bool Initialize();
   bool Probe(uint8_t address);
};