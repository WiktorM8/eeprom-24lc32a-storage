#include "storage/config/configblock.h"
#include "storage/config/superblockConfig.h"
#include "storage/eepromStorage.h"
#include "storage/utils/crc.h"

#include <gtest/gtest.h>

namespace {
void recalculateCrc(Superblock& sb) {
    std::span<const uint8_t> bytes(
        reinterpret_cast<const uint8_t*>(&sb),
        sizeof(Superblock) - sizeof(sb.crc)
    );
    sb.crc = Crc::crc16(bytes);
}
} // namespace

TEST(SeqArithmeticTest, BasicOrdering) {
    EXPECT_TRUE(EepromStorage::isSeqNewer(1, 0));
    EXPECT_TRUE(EepromStorage::isSeqNewer(245, 0));
    EXPECT_FALSE(EepromStorage::isSeqNewer(0, 1));
    EXPECT_FALSE(EepromStorage::isSeqNewer(42, 42));
}

TEST(SeqArithmeticTest, CrossingMidpoint) {
    EXPECT_TRUE(EepromStorage::isSeqNewer(32768, 32766));
    EXPECT_FALSE(EepromStorage::isSeqNewer(32766, 32768));
    EXPECT_TRUE(EepromStorage::isSeqNewer(32800, 32700));
    EXPECT_FALSE(EepromStorage::isSeqNewer(32700, 32800));
}

TEST(SeqArithmeticTest, WrapAroundModulo65535) {
    EXPECT_TRUE(EepromStorage::isSeqNewer(0, 65534));
    EXPECT_TRUE(EepromStorage::isSeqNewer(1, 65534));
    EXPECT_TRUE(EepromStorage::isSeqNewer(100, 65450));

    EXPECT_FALSE(EepromStorage::isSeqNewer(65534, 0));
    EXPECT_FALSE(EepromStorage::isSeqNewer(65534, 1));
    EXPECT_FALSE(EepromStorage::isSeqNewer(65450, 100));
}

TEST(SeqArithmeticTest, EmptySeqIsAlwaysOlder) {
    EXPECT_TRUE(EepromStorage::isSeqNewer(0, storage_superblock::kEmptySeq));
    EXPECT_TRUE(EepromStorage::isSeqNewer(100, storage_superblock::kEmptySeq));
    EXPECT_FALSE(EepromStorage::isSeqNewer(storage_superblock::kEmptySeq, storage_superblock::kEmptySeq));
}

TEST(SuperblockValidationTest, ValidSuperblockPasses) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::OK);
}

TEST(SuperblockValidationTest, WrongMagicFails) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    sb.magic_bytes[0] = 'X';
    recalculateCrc(sb);
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
}

TEST(SuperblockValidationTest, WrongVersionFails) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    sb.version = 99;
    recalculateCrc(sb);
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
}

TEST(SuperblockValidationTest, CorruptedCrcFails) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    sb.crc ^= 0x0001;
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
}

TEST(SuperblockValidationTest, InvalidSizesOrBoundsFail) {
    {
        Superblock sb = storage_superblock::getConfiguredSuperblock();
        sb.total_size = 8192;
        recalculateCrc(sb);
        EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
    }
    {
        Superblock sb = storage_superblock::getConfiguredSuperblock();
        sb.config_offset = 16; // overlaps superblock
        recalculateCrc(sb);
        EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
    }
    {
        Superblock sb = storage_superblock::getConfiguredSuperblock();
        sb.log_record_size = 8; // mismatch with sizeof(LogRecord) == 16
        recalculateCrc(sb);
        EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
    }
    {
        Superblock sb = storage_superblock::getConfiguredSuperblock();
        sb.log_size = 3930; // not divisible by 16
        recalculateCrc(sb);
        EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
    }
}

TEST(SuperblockValidationTest, OverlappingPartitionsFail) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    sb.log_offset = sb.config_offset + 64; // overlaps config
    sb.log_size = 160;
    recalculateCrc(sb);
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::CORRUPTED);
}

TEST(SuperblockValidationTest, ReversedPartitionOrderStillValid) {
    Superblock sb = storage_superblock::getConfiguredSuperblock();
    sb.log_offset = 0x0020;
    sb.log_size = 3936;
    sb.config_offset = 0x0020 + 3936;
    sb.config_size = 128;
    recalculateCrc(sb);
    EXPECT_EQ(EepromStorage::validateSuperblock(sb), MountStatus::OK);
}

TEST(ConfigBlockValidationTest, ValidConfigPasses) {
    ConfigBlock cb = storage_configblock::getConfiguredConfig();
    EXPECT_EQ(EepromStorage::validateConfigblock(cb), MountStatus::OK);
}

TEST(ConfigBlockValidationTest, ModifiedFieldWithoutCrcUpdateFails) {
    ConfigBlock cb = storage_configblock::getConfiguredConfig();
    cb.temp_warn_c = 99.0f;
    EXPECT_EQ(EepromStorage::validateConfigblock(cb), MountStatus::CORRUPTED_CONFIG);
}
