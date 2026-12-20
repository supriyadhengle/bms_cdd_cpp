/**
 * @file    Adbms6832Driver.cpp
 * @brief   Implementation of the ADBMS6832 daisy-chain driver.
 */
#include "bms/Adbms6832Driver.hpp"

#include <cstddef>

#include "bms/Pec.hpp"

namespace bms {

namespace {

/// Total bytes of a frame that carries one 6-byte register per device.
constexpr std::size_t kRegisterFrameSize =
    adbms::kCommandFrameSize +
    (static_cast<std::size_t>(adbms::kDataFrameSize) * config::kNumDevices);

/// Configuration register A written at start-up. Bit 7 of byte 0 = REFON (keep reference on).
/// Verify the bit layout against the ADBMS6832 data sheet.
constexpr std::array<std::uint8_t, adbms::kRegisterSize> kDefaultConfigA{0x80U, 0x00U, 0x00U,
                                                                         0x00U, 0x00U, 0x00U};

}  // namespace

Adbms6832Driver::Adbms6832Driver(ISpi& spi) : spi_{spi} {}

void Adbms6832Driver::buildCommandFrame(const adbms::Command& cmd, std::uint8_t* frame) {
    frame[0] = cmd.byte0;
    frame[1] = cmd.byte1;
    const std::uint16_t pec = pec::pec15(frame, 2U);
    frame[2] = static_cast<std::uint8_t>(pec >> 8U);
    frame[3] = static_cast<std::uint8_t>(pec & 0xFFU);
}

void Adbms6832Driver::onCommandSent(const adbms::Command& cmd) {
    if ((cmd.byte0 == adbms::RSTCC.byte0 && cmd.byte1 == adbms::RSTCC.byte1) ||
        (cmd.byte0 == adbms::SRST.byte0 && cmd.byte1 == adbms::SRST.byte1)) {
        commandCounter_ = 0U;
    } else if (cmd.incrementsCounter) {
        commandCounter_ = (commandCounter_ >= adbms::kCommandCounterMax)
                              ? 1U
                              : static_cast<std::uint8_t>(commandCounter_ + 1U);
    } else {
        // Read commands leave the counter unchanged.
    }
}

void Adbms6832Driver::sendCommand(const adbms::Command& cmd) {
    std::array<std::uint8_t, adbms::kCommandFrameSize> tx{};
    std::array<std::uint8_t, adbms::kCommandFrameSize> rx{};
    buildCommandFrame(cmd, tx.data());
    spi_.transfer(tx.data(), rx.data(), tx.size());
    onCommandSent(cmd);
}

void Adbms6832Driver::writeRegister(const adbms::Command& cmd,
                                    const std::array<std::uint8_t, adbms::kRegisterSize>& data) {
    std::array<std::uint8_t, kRegisterFrameSize> tx{};
    std::array<std::uint8_t, kRegisterFrameSize> rx{};
    buildCommandFrame(cmd, tx.data());

    // Written data uses command counter 0 in its PEC10.
    const std::uint16_t pec = pec::pec10(data.data(), data.size(), 0U);
    // In a daisy chain the data for the device furthest from the MCU is sent first.
    // All devices get the same value here, so the order does not matter.
    for (std::size_t device = 0U; device < config::kNumDevices; ++device) {
        const std::size_t offset = adbms::kCommandFrameSize + (device * adbms::kDataFrameSize);
        for (std::size_t i = 0U; i < data.size(); ++i) {
            tx[offset + i] = data[i];
        }
        tx[offset + 6U] = static_cast<std::uint8_t>((pec >> 8U) & 0x03U);
        tx[offset + 7U] = static_cast<std::uint8_t>(pec & 0xFFU);
    }
    spi_.transfer(tx.data(), rx.data(), tx.size());
    onCommandSent(cmd);
}

AfeStatus Adbms6832Driver::readRegister(const adbms::Command& cmd, RegisterData& out) {
    std::array<std::uint8_t, kRegisterFrameSize> tx{};
    std::array<std::uint8_t, kRegisterFrameSize> rx{};
    tx.fill(0xFFU);
    buildCommandFrame(cmd, tx.data());
    spi_.transfer(tx.data(), rx.data(), tx.size());
    onCommandSent(cmd);

    AfeStatus status = AfeStatus::Ok;
    for (std::size_t device = 0U; device < config::kNumDevices; ++device) {
        const std::size_t offset = adbms::kCommandFrameSize + (device * adbms::kDataFrameSize);
        for (std::size_t i = 0U; i < adbms::kRegisterSize; ++i) {
            out[device][i] = rx[offset + i];
        }
        const std::uint8_t counterByte = rx[offset + 6U];
        const auto receivedCounter = static_cast<std::uint8_t>(counterByte >> 2U);
        const auto receivedPec =
            static_cast<std::uint16_t>(((counterByte & 0x03U) << 8U) | rx[offset + 7U]);
        const std::uint16_t expectedPec =
            pec::pec10(out[device].data(), adbms::kRegisterSize, receivedCounter);

        if (receivedPec != expectedPec) {
            status = AfeStatus::PecError;
            break;
        }
        if (receivedCounter != commandCounter_) {
            status = AfeStatus::CounterMismatch;
            break;
        }
    }
    return status;
}

AfeStatus Adbms6832Driver::init() {
    spi_.wakeUp();
    sendCommand(adbms::SRST);
    writeRegister(adbms::WRCFGA, kDefaultConfigA);

    // Read back the configuration to prove that every device answers correctly.
    RegisterData readBack{};
    const AfeStatus status = readRegister(adbms::RDCFGA, readBack);
    if (status == AfeStatus::Ok) {
        sendCommand(adbms::ADCV_CONT_RD);  // continuous C-ADC + redundant S-ADC
        initialized_ = true;
    }
    return status;
}

AfeStatus Adbms6832Driver::readCellVoltages(PackVoltages& out) {
    if (!initialized_) {
        return AfeStatus::NotInitialized;
    }

    spi_.wakeUp();
    sendCommand(adbms::SNAP);  // freeze results so all groups belong to the same sample

    AfeStatus status = AfeStatus::Ok;
    RegisterData raw{};
    for (std::size_t group = 0U;
         (group < adbms::kCellVoltageGroups.size()) && (status == AfeStatus::Ok); ++group) {
        status = readRegister(adbms::kCellVoltageGroups[group], raw);
        for (std::size_t device = 0U; (device < config::kNumDevices) && (status == AfeStatus::Ok);
             ++device) {
            for (std::size_t i = 0U; i < adbms::kCellsPerRegister; ++i) {
                const std::size_t cell = (group * adbms::kCellsPerRegister) + i;
                if (cell < config::kCellsPerDevice) {
                    // Little endian: low byte first.
                    const auto code = static_cast<std::int16_t>(
                        static_cast<std::uint16_t>(raw[device][2U * i]) |
                        static_cast<std::uint16_t>(raw[device][(2U * i) + 1U] << 8U));
                    out[device][cell] = CellVoltage{adbms::codeToMilliVolt(code)};
                }
            }
        }
    }

    sendCommand(adbms::UNSNAP);
    return status;
}

}  // namespace bms
