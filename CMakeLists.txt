cmake_minimum_required(VERSION 3.31)
project(eeprom_24lc32a_storage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(eeprom_app
    src/config/config.h
    src/main.cpp
)

add_library(i2c_driver STATIC
    src/drivers/bus/i2c/i2cDriver.h
    src/drivers/bus/i2c/i2cDriver.cpp
)

target_include_directories(i2c_driver PUBLIC src)
target_compile_options(i2c_driver PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_library(gpio_driver STATIC
    src/drivers/bus/gpio/gpioDriver.h
    src/drivers/bus/gpio/gpioDriver.cpp
)

target_include_directories(gpio_driver PUBLIC src)
target_compile_options(gpio_driver PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(gpio_driver PUBLIC gpiod)

target_link_libraries(eeprom_app PRIVATE i2c_driver gpio_driver)

target_compile_options(eeprom_app PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIODXX REQUIRED libgpiodcxx)
target_include_directories(eeprom_app PRIVATE ${GPIODXX_INCLUDE_DIRS})
target_link_libraries(eeprom_app PRIVATE ${GPIODXX_LIBRARIES})
target_link_libraries(eeprom_app PRIVATE gpiod)