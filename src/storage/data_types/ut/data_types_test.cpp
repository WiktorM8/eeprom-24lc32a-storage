#include "storage/config/configblock.h"
#include "storage/config/superblockConfig.h"
#include "storage/data_types/config_block.h"
#include "storage/data_types/log_record.h"
#include "storage/data_types/superblock.h"
#include "storage/utils/crc.h"

#include <cstring>
#include <gtest/gtest.h>

TEST(SuperblockTypeTest, DefaultConfiguredSuperblockIsValid) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();

    EXPECT_EQ(sizeof(Superblock), 32U);
    EXPECT_EQ(std::memcmp(sb.magic_bytes, storage_superblock::kMagic, 4), 0);
    EXPECT_EQ(sb.version, storage_superblock::kVersion);
    EXPECT_EQ(sb.page_size, storage_superblock::kPageSize);
    EXPECT_EQ(sb.total_size, storage_superblock::kTotalSize);
    EXPECT_EQ(sb.config_offset, storage_superblock::kConfigOffset);
    EXPECT_EQ(sb.config_size, storage_superblock::kConfigSize);
    EXPECT_EQ(sb.log_offset, storage_superblock::kLogOffset);
    EXPECT_EQ(sb.log_size, storage_superblock::kLogSize);
    EXPECT_EQ(sb.log_record_size, storage_superblock::kLogRecordSize);

    std::span<const uint8_t> bytes(
        reinterpret_cast<const uint8_t*>(&sb),
        sizeof(Superblock) - sizeof(sb.crc)
    );
    EXPECT_EQ(sb.crc, Crc::crc16(bytes));
}

TEST(ConfigBlockTypeTest, DefaultConfiguredConfigIsValid) {
    ConfigBlock cb = storage_configblock::getConfiguredConfig();

    EXPECT_EQ(sizeof(ConfigBlock), 128U);
    EXPECT_STREQ(cb.device_name, storage_configblock::kDeviceName);
    EXPECT_FLOAT_EQ(cb.temp_warn_c, storage_configblock::kTempWarnC);
    EXPECT_EQ(cb.log_interval_sec, storage_configblock::kLogIntervalSec);
    EXPECT_EQ(cb.min_log_level, storage_configblock::kMinLogLevel);

    std::span<const uint8_t> bytes(
        reinterpret_cast<const uint8_t*>(&cb),
        sizeof(ConfigBlock) - sizeof(cb.crc)
    );
    EXPECT_EQ(cb.crc, Crc::crc16(bytes));
}

TEST(LogRecordMetaTest, SetAndGetEventTypeAndLevel) {
    LogRecord rec{};
    ASSERT_TRUE(rec.SetMeta(EventType::CPU_TEMP_WARNING, LogLevel::WARNING));

    EXPECT_EQ(rec.GetEventType(), EventType::CPU_TEMP_WARNING);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::WARNING);
}

TEST(LogRecordMetaTest, OverwritingMetaClearsPreviousBits) {
    LogRecord rec{};
    ASSERT_TRUE(rec.SetMeta(EventType::CONFIG_CHANGED, LogLevel::CRITICAL));
    EXPECT_EQ(rec.GetEventType(), EventType::CONFIG_CHANGED);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::CRITICAL);

    // Overwrite with lower bit values to verify old bits are properly masked out
    ASSERT_TRUE(rec.SetMeta(EventType::BOOT, LogLevel::INFO));
    EXPECT_EQ(rec.GetEventType(), EventType::BOOT);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::INFO);
}

TEST(LogRecordMetaTest, ChangingLevelPreservesEventTypeAndViceVersa) {
    LogRecord rec{};
    ASSERT_TRUE(rec.SetEventType(EventType::CPU_TEMP));
    ASSERT_TRUE(rec.SetLogLevel(LogLevel::ERROR));

    EXPECT_EQ(rec.GetEventType(), EventType::CPU_TEMP);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::ERROR);

    ASSERT_TRUE(rec.SetLogLevel(LogLevel::DEBUG));
    EXPECT_EQ(rec.GetEventType(), EventType::CPU_TEMP);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::DEBUG);

    ASSERT_TRUE(rec.SetEventType(EventType::CONFIG_CHANGED));
    EXPECT_EQ(rec.GetEventType(), EventType::CONFIG_CHANGED);
    EXPECT_EQ(rec.GetLogLevel(), LogLevel::DEBUG);
}

TEST(LogRecordMetaTest, RejectsOutOfRangeValues) {
    LogRecord rec{};
    EXPECT_FALSE(rec.SetEventType(static_cast<EventType>(32)));
    EXPECT_FALSE(rec.SetLogLevel(static_cast<LogLevel>(8)));
    EXPECT_FALSE(rec.SetMeta(static_cast<EventType>(32), LogLevel::INFO));
    EXPECT_FALSE(rec.SetMeta(EventType::BOOT, static_cast<LogLevel>(8)));
}
