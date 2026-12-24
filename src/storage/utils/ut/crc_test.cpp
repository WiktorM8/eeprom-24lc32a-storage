#include "storage/utils/crc.h"
#include "storage/data_types/log_record.h"
#include "storage/data_types/superblock.h"

#include <array>
#include <gtest/gtest.h>

namespace {
    constexpr std::array<uint8_t, 9> kStandardCheckData = {
        '1', '2', '3', '4', '5', '6', '7', '8', '9'
    };
} // namespace

TEST(Crc8Test, StandardCheckValue) {
    EXPECT_EQ(Crc::crc8(kStandardCheckData), 0xF4);
}

TEST(Crc8Test, EmptyInputReturnsInit) {
    std::span<const uint8_t> empty;
    EXPECT_EQ(Crc::crc8(empty), 0x00);
}

TEST(Crc8Test, SingleBitFlipChangesResult) {
    auto modified = kStandardCheckData;
    modified[4] ^= 0x01;
    EXPECT_NE(Crc::crc8(kStandardCheckData), Crc::crc8(modified));
}

TEST(Crc8Test, WorksWithLogRecordStruct) {
    LogRecord rec{};
    rec.timestamp = 1700000000;
    rec.seq = 42;
    rec.SetMeta(EventType::CPU_TEMP, LogLevel::INFO);
    rec.payload[0] = 0xAA;

    std::span<const uint8_t> bytes(
        reinterpret_cast<const uint8_t*>(&rec),
        sizeof(LogRecord) - sizeof(rec.crc)
    );
    uint8_t crc_before = Crc::crc8(bytes);

    rec.payload[0] = 0xAB;
    uint8_t crc_after = Crc::crc8(bytes);

    EXPECT_NE(crc_before, crc_after);
}

TEST(Crc16Test, StandardCheckValue) {
    EXPECT_EQ(Crc::crc16(kStandardCheckData), 0x29B1);
}

TEST(Crc16Test, EmptyInputReturnsInit) {
    std::span<const uint8_t> empty;
    EXPECT_EQ(Crc::crc16(empty), 0xFFFF);
}

TEST(Crc16Test, AllZerosNotZero) {
    std::array<uint8_t, 16> zeros{};
    EXPECT_NE(Crc::crc16(zeros), 0x0000);
}

TEST(Crc16Test, SingleBitFlipChangesResult) {
    auto modified = kStandardCheckData;
    modified[0] ^= 0x80;
    EXPECT_NE(Crc::crc16(kStandardCheckData), Crc::crc16(modified));
}

TEST(Crc16Test, WorksWithSuperblockStruct) {
    Superblock sb{};
    sb.magic_bytes[0] = 'W';
    sb.magic_bytes[1] = 'I';
    sb.magic_bytes[2] = 'M';
    sb.magic_bytes[3] = 'U';
    sb.version = 1;

    std::span<const uint8_t> bytes(
        reinterpret_cast<const uint8_t*>(&sb),
        sizeof(Superblock) - sizeof(sb.crc)
    );
    uint16_t crc_before = Crc::crc16(bytes);

    sb.version = 2;
    uint16_t crc_after = Crc::crc16(bytes);

    EXPECT_NE(crc_before, crc_after);
}
