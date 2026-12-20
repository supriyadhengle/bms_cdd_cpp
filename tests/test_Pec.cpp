/**
 * @file    test_Pec.cpp
 * @brief   Unit tests for PEC15 / PEC10.
 */
#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "bms/Pec.hpp"

TEST(Pec15, TableMatchesPublishedValues) {
    // First entries of the CRC15 table published in the foxBMS 2 driver.
    EXPECT_EQ(bms::pec::kPec15Table[0], 0x0000U);
    EXPECT_EQ(bms::pec::kPec15Table[1], 0x4599U);
    EXPECT_EQ(bms::pec::kPec15Table[2], 0x4EABU);
    EXPECT_EQ(bms::pec::kPec15Table[3], 0x0B32U);
    EXPECT_EQ(bms::pec::kPec15Table[255], 0x0095U);
}

TEST(Pec15, KnownVector) {
    // Classic ADI example: command 0x0001 (WRCFGA) has PEC 0x3D6E.
    const std::array<std::uint8_t, 2> cmd{0x00U, 0x01U};
    EXPECT_EQ(bms::pec::pec15(cmd.data(), cmd.size()), 0x3D6EU);
}

TEST(Pec15, LowestBitIsAlwaysZero) {
    const std::array<std::uint8_t, 2> cmd{0x02U, 0x60U};
    EXPECT_EQ(bms::pec::pec15(cmd.data(), cmd.size()) & 0x0001U, 0U);
}

TEST(Pec10, TableMatchesPublishedValues) {
    EXPECT_EQ(bms::pec::kPec10Table[1], 0x08FU);
    EXPECT_EQ(bms::pec::kPec10Table[2], 0x11EU);
    EXPECT_EQ(bms::pec::kPec10Table[255], 0x0BEU);
}

TEST(Pec10, ResultFitsInTenBits) {
    const std::array<std::uint8_t, 6> data{0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
    EXPECT_LE(bms::pec::pec10(data.data(), data.size(), 63U), 0x3FFU);
}

TEST(Pec10, DetectsSingleBitFlip) {
    std::array<std::uint8_t, 6> data{0x10U, 0x20U, 0x30U, 0x40U, 0x50U, 0x60U};
    const std::uint16_t good = bms::pec::pec10(data.data(), data.size(), 5U);
    data[3] ^= 0x04U;
    EXPECT_NE(bms::pec::pec10(data.data(), data.size(), 5U), good);
}

TEST(Pec10, CommandCounterChangesPec) {
    const std::array<std::uint8_t, 6> data{0x10U, 0x20U, 0x30U, 0x40U, 0x50U, 0x60U};
    EXPECT_NE(bms::pec::pec10(data.data(), data.size(), 1U),
              bms::pec::pec10(data.data(), data.size(), 2U));
}
