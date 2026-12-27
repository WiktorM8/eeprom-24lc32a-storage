cmake_minimum_required(VERSION 3.31)
project(eeprom_24lc32a_storage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED libgpiod)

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

target_include_directories(gpio_driver PUBLIC src ${GPIOD_INCLUDE_DIRS})
target_compile_options(gpio_driver PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(gpio_driver PUBLIC ${GPIOD_LIBRARIES})

add_library(eeprom_driver STATIC
    src/drivers/device/eeprom24LC32A/config/config.h
    src/drivers/device/eeprom24LC32A/eeprom24LC32A.h
    src/drivers/device/eeprom24LC32A/eeprom24LC32A.cpp
)

target_include_directories(eeprom_driver PUBLIC src)
target_compile_options(eeprom_driver PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(eeprom_driver PUBLIC i2c_driver gpio_driver)

add_library(storage_utils STATIC
    src/storage/utils/crc.h
    src/storage/utils/crc.cpp
)

target_include_directories(storage_utils PUBLIC src)
target_compile_options(storage_utils PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_library(eeprom_storage STATIC
    src/storage/eepromStorage.h
    src/storage/eepromStorage.cpp
)

target_include_directories(eeprom_storage PUBLIC src)
target_compile_options(eeprom_storage PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(eeprom_storage PUBLIC eeprom_driver storage_utils)

add_library(eeprom_cli STATIC
    src/cli/eepromCli.h
    src/cli/eepromCli.cpp
)

target_include_directories(eeprom_cli PUBLIC src)
target_compile_options(eeprom_cli PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(eeprom_cli PUBLIC eeprom_storage)

add_executable(eeprom_app
    src/main.cpp
)

target_compile_options(eeprom_app PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(eeprom_app PRIVATE eeprom_cli)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

add_executable(storage_tests
    src/storage/utils/ut/crc_test.cpp
    src/storage/data_types/ut/data_types_test.cpp
    src/storage/ut/eeprom_storage_test.cpp
)

target_compile_options(storage_tests PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(storage_tests PRIVATE eeprom_storage GTest::gtest_main)

gtest_discover_tests(storage_tests)