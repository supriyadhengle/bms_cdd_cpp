/**
 * @file    SimulatedAdbms6832.cpp
 * @brief   Implementation of the ADBMS6832 chain simulator.
 */
#include "SimulatedAdbms6832.hpp"

#include "bms/Pec.hpp"

namespace bms::sim {

namespace {

constexpr std::int32_t kDefaultCellMv = 3300;  ///< Cell voltage after reset().

/**
 * @brief  Compares received command bytes with a command definition.
 * @param  byte0 First received byte.
 * @param  byte1 Second received byte.
 * @param  cmd   Command definition.
 * @return True if both bytes match.
 */
constexpr bool isCommand(std::uint8_t byte0, std::uint8_t byte1, const adbms::Command& cmd) {
    return (byte0 == cmd.byte0) && (byte1 == cmd.byte1);
}

/**
 * @brief  Finds the cell voltage register group addressed by a read command.
 * @param  byte1 Second command byte.
 * @return Group index 0..5 (A..F), or -1 if it is not a cell voltage read.
 */
int cellGroupIndex(std::uint8_t byte1) {
    for (std::size_t i = 0U; i < adbms::kCellVoltageGroups.size(); ++i) {
        if (adbms::kCellVoltageGroups[i].byte1 == byte1) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}  // namespace

SimulatedAdbms6832::SimulatedAdbms6832() {
    reset();
}

void SimulatedAdbms6832::reset() {
    for (Device& device : devices_) {
        device.cellCodes.fill(adbms::milliVoltToCode(kDefaultCellMv));
        device.configA.fill(0U);
    }
    commandCounter_ = 0U;
    commandPecErrors_ = 0U;
    wakeUps_ = 0U;
    corruptResponses_ = false;
}

void SimulatedAdbms6832::wakeUp() {
    ++wakeUps_;
}

void SimulatedAdbms6832::setCellVoltage(std::size_t device, std::size_t cell, CellVoltage voltage) {
    devices_.at(device).cellCodes.at(cell) = adbms::milliVoltToCode(voltage.mv());
}

void SimulatedAdbms6832::setAllCellVoltages(CellVoltage voltage) {
    for (Device& device : devices_) {
        device.cellCodes.fill(adbms::milliVoltToCode(voltage.mv()));
    }
}

void SimulatedAdbms6832::incrementCounter() {
    commandCounter_ = (commandCounter_ >= adbms::kCommandCounterMax)
                          ? 1U
                          : static_cast<std::uint8_t>(commandCounter_ + 1U);
}

void SimulatedAdbms6832::transfer(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) {
    for (std::size_t i = 0U; i < length; ++i) {
        rx[i] = 0xFFU;  // idle bus level
    }
    if (length < adbms::kCommandFrameSize) {
        return;
    }

    const auto receivedPec =
        static_cast<std::uint16_t>((static_cast<unsigned>(tx[2]) << 8U) | tx[3]);
    if (receivedPec != pec::pec15(tx, 2U)) {
        ++commandPecErrors_;  // a real device ignores the command
        return;
    }

    const std::uint8_t byte0 = tx[0];
    const std::uint8_t byte1 = tx[1];

    if (isCommand(byte0, byte1, adbms::SRST)) {
        reset();
        return;
    }
    if (isCommand(byte0, byte1, adbms::RSTCC)) {
        commandCounter_ = 0U;
        return;
    }
    if (isCommand(byte0, byte1, adbms::WRCFGA)) {
        handleWrite(byte1, tx, length);
        incrementCounter();
        return;
    }
    if (byte0 == 0x00U && (cellGroupIndex(byte1) >= 0 || byte1 == adbms::RDCFGA.byte1)) {
        handleRead(byte1, rx, length);  // reads do not change the counter
        return;
    }
    // Every other known command (ADCV, SNAP, UNSNAP, ...) increments the counter.
    incrementCounter();
}

void SimulatedAdbms6832::handleWrite(std::uint8_t byte1, const std::uint8_t* tx,
                                     std::size_t length) {
    (void)byte1;  // only WRCFGA is simulated so far
    for (std::size_t chunk = 0U; chunk < config::kNumDevices; ++chunk) {
        const std::size_t offset = adbms::kCommandFrameSize + (chunk * adbms::kDataFrameSize);
        if (offset + adbms::kDataFrameSize > length) {
            return;
        }
        const std::uint16_t pec = pec::pec10(&tx[offset], adbms::kRegisterSize, 0U);
        const auto receivedPec =
            static_cast<std::uint16_t>(((tx[offset + 6U] & 0x03U) << 8U) | tx[offset + 7U]);
        if (pec != receivedPec) {
            continue;  // device rejects corrupted data
        }
        // The first data block shifted in ends up in the device furthest from the MCU.
        Device& device = devices_[config::kNumDevices - 1U - chunk];
        for (std::size_t i = 0U; i < adbms::kRegisterSize; ++i) {
            device.configA[i] = tx[offset + i];
        }
    }
}

void SimulatedAdbms6832::fillRegister(const Device& device, std::uint8_t byte1,
                                      std::array<std::uint8_t, adbms::kRegisterSize>& out) {
    if (byte1 == adbms::RDCFGA.byte1) {
        out = device.configA;
        return;
    }
    const int group = cellGroupIndex(byte1);
    for (std::size_t i = 0U; i < adbms::kCellsPerRegister; ++i) {
        const std::size_t cell = (static_cast<std::size_t>(group) * adbms::kCellsPerRegister) + i;
        // Unused register slots read as 0x8000 (cleared value).
        const auto code = static_cast<std::uint16_t>(
            (cell < config::kCellsPerDevice) ? static_cast<std::uint16_t>(device.cellCodes[cell])
                                             : 0x8000U);
        out[2U * i] = static_cast<std::uint8_t>(code & 0xFFU);
        out[(2U * i) + 1U] = static_cast<std::uint8_t>(code >> 8U);
    }
}

void SimulatedAdbms6832::handleRead(std::uint8_t byte1, std::uint8_t* rx,
                                    std::size_t length) const {
    for (std::size_t device = 0U; device < config::kNumDevices; ++device) {
        const std::size_t offset = adbms::kCommandFrameSize + (device * adbms::kDataFrameSize);
        if (offset + adbms::kDataFrameSize > length) {
            return;
        }
        std::array<std::uint8_t, adbms::kRegisterSize> data{};
        fillRegister(devices_[device], byte1, data);
        std::uint16_t pec = pec::pec10(data.data(), data.size(), commandCounter_);
        if (corruptResponses_) {
            pec = static_cast<std::uint16_t>(pec ^ 0x0001U);
        }
        for (std::size_t i = 0U; i < data.size(); ++i) {
            rx[offset + i] = data[i];
        }
        rx[offset + 6U] = static_cast<std::uint8_t>((static_cast<unsigned>(commandCounter_) << 2U) |
                                                    ((static_cast<unsigned>(pec) >> 8U) & 0x03U));
        rx[offset + 7U] = static_cast<std::uint8_t>(pec & 0xFFU);
    }
}

}  // namespace bms::sim
