/**
 * @file    test_Adbms6832Driver.cpp
 * @brief   Unit tests for the ADBMS6832 driver.
 *
 * Two techniques are shown:
 *  - the simulator (a "fake" that behaves like real chips), for behaviour tests;
 *  - a GoogleMock mock of ISpi, to check exact calls and bytes on the bus.
 */
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

#include "SimulatedAdbms6832.hpp"
#include "bms/Adbms6832Driver.hpp"
#include "bms/Pec.hpp"

using bms::AfeStatus;
using bms::CellVoltage;
using bms::sim::SimulatedAdbms6832;
using ::testing::_;
using ::testing::AtLeast;
using ::testing::Invoke;

// ---------------------------------------------------------------- simulator

TEST(Adbms6832Driver, ReadBeforeInitFails) {
    SimulatedAdbms6832 chip;
    bms::Adbms6832Driver driver{chip};
    bms::PackVoltages pack{};
    EXPECT_EQ(driver.readCellVoltages(pack), AfeStatus::NotInitialized);
}

TEST(Adbms6832Driver, InitWritesConfigurationToEveryDevice) {
    SimulatedAdbms6832 chip;
    bms::Adbms6832Driver driver{chip};
    ASSERT_EQ(driver.init(), AfeStatus::Ok);
    for (std::size_t d = 0U; d < bms::config::kNumDevices; ++d) {
        EXPECT_EQ(chip.configA(d)[0], 0x80U) << "device " << d;
    }
    EXPECT_EQ(chip.commandPecErrors(), 0U);
}

TEST(Adbms6832Driver, ReadsAllCellVoltages) {
    SimulatedAdbms6832 chip;
    bms::Adbms6832Driver driver{chip};
    ASSERT_EQ(driver.init(), AfeStatus::Ok);
    chip.setAllCellVoltages(CellVoltage{3600});
    chip.setCellVoltage(1U, 17U, CellVoltage{4050});  // last cell, register group F

    bms::PackVoltages pack{};
    ASSERT_EQ(driver.readCellVoltages(pack), AfeStatus::Ok);
    EXPECT_EQ(pack[0][0].mv(), 3600);
    EXPECT_EQ(pack[1][16].mv(), 3600);
    EXPECT_EQ(pack[1][17].mv(), 4050);
}

TEST(Adbms6832Driver, DetectsCorruptedResponse) {
    SimulatedAdbms6832 chip;
    bms::Adbms6832Driver driver{chip};
    ASSERT_EQ(driver.init(), AfeStatus::Ok);
    chip.setCorruptResponses(true);
    bms::PackVoltages pack{};
    EXPECT_EQ(driver.readCellVoltages(pack), AfeStatus::PecError);
}

TEST(Adbms6832Driver, CommandCounterStaysInSync) {
    SimulatedAdbms6832 chip;
    bms::Adbms6832Driver driver{chip};
    ASSERT_EQ(driver.init(), AfeStatus::Ok);
    bms::PackVoltages pack{};
    for (int i = 0; i < 40; ++i) {  // 80 counted commands: forces a wrap past 63
        ASSERT_EQ(driver.readCellVoltages(pack), AfeStatus::Ok) << "cycle " << i;
    }
    EXPECT_EQ(driver.expectedCommandCounter(), chip.commandCounter());
}

// ---------------------------------------------------------------- mock

namespace {

class MockSpi : public bms::ISpi {
  public:
    MOCK_METHOD(void, wakeUp, (), (override));
    MOCK_METHOD(void, transfer, (const std::uint8_t* tx, std::uint8_t* rx, std::size_t length),
                (override));
};

}  // namespace

TEST(Adbms6832Driver, InitWakesChainFirstAndSendsValidPec15) {
    MockSpi spi;
    std::vector<std::vector<std::uint8_t>> frames;

    ::testing::InSequence seq;
    EXPECT_CALL(spi, wakeUp()).Times(1);
    EXPECT_CALL(spi, transfer(_, _, _))
        .Times(AtLeast(1))
        .WillRepeatedly(Invoke([&frames](const std::uint8_t* tx, std::uint8_t* rx, std::size_t n) {
            frames.emplace_back(tx, tx + n);
            for (std::size_t i = 0; i < n; ++i) {
                rx[i] = 0xFFU;  // nobody answers: the read-back must fail
            }
        }));

    bms::Adbms6832Driver driver{spi};
    EXPECT_EQ(driver.init(), AfeStatus::PecError);

    ASSERT_FALSE(frames.empty());
    for (const auto& frame : frames) {
        ASSERT_GE(frame.size(), 4U);
        const auto pec = static_cast<std::uint16_t>((frame[2] << 8U) | frame[3]);
        EXPECT_EQ(pec, bms::pec::pec15(frame.data(), 2U));
    }
    // First command after wake-up is the soft reset SRST (0x0027).
    EXPECT_EQ(frames.front()[0], 0x00U);
    EXPECT_EQ(frames.front()[1], 0x27U);
}
