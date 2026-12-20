/**
 * @file    SimulatedAdbms6832.hpp
 * @brief   PC simulation of an ADBMS6832 daisy chain, seen through the SPI bus.
 *
 * The simulator answers SPI frames the way real devices would: it checks the
 * PEC15 of each command, stores written configuration, returns cell voltage
 * registers with PEC10 and a command counter. Tests use it to exercise the
 * real driver code without hardware, and can inject faults.
 */
#ifndef BMS_SIM_SIMULATED_ADBMS6832_HPP
#define BMS_SIM_SIMULATED_ADBMS6832_HPP

#include <array>
#include <cstddef>
#include <cstdint>

#include "bms/Adbms6832Commands.hpp"
#include "bms/Config.hpp"
#include "bms/ISpi.hpp"
#include "bms/Types.hpp"

namespace bms::sim {

/**
 * @brief Simulated chain of config::kNumDevices ADBMS6832 devices.
 */
class SimulatedAdbms6832 final : public ISpi {
  public:
    /// Creates a chain in power-on state (see reset()).
    SimulatedAdbms6832();

    /// @copydoc ISpi::wakeUp
    void wakeUp() override;

    /// @copydoc ISpi::transfer
    void transfer(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) override;

    /// Restores power-on state: all cells 3300 mV, counters 0, no fault injection.
    void reset();

    /**
     * @brief Sets the voltage of one cell.
     * @param device Device index.
     * @param cell   Cell index within the device.
     * @param voltage New voltage.
     */
    void setCellVoltage(std::size_t device, std::size_t cell, CellVoltage voltage);

    /**
     * @brief Sets every cell of every device to the same voltage.
     * @param voltage New voltage.
     */
    void setAllCellVoltages(CellVoltage voltage);

    /**
     * @brief While enabled, every data block sent back has a wrong PEC10.
     * @param enabled True to corrupt responses.
     */
    void setCorruptResponses(bool enabled) { corruptResponses_ = enabled; }

    /// @return Number of commands rejected because of a wrong PEC15.
    [[nodiscard]] std::uint32_t commandPecErrors() const { return commandPecErrors_; }

    /// @return Number of wake-up calls received.
    [[nodiscard]] std::uint32_t wakeUpCount() const { return wakeUps_; }

    /**
     * @brief  Configuration register A of a device as last written.
     * @param  device Device index.
     * @return Register contents.
     */
    [[nodiscard]] const std::array<std::uint8_t, adbms::kRegisterSize>& configA(
        std::size_t device) const {
        return devices_[device].configA;
    }

    /// @return Command counter of the devices.
    [[nodiscard]] std::uint8_t commandCounter() const { return commandCounter_; }

  private:
    /// State of one simulated device.
    struct Device {
        std::array<std::int16_t, config::kCellsPerDevice> cellCodes{};  ///< Raw C-ADC results.
        std::array<std::uint8_t, adbms::kRegisterSize> configA{};       ///< Configuration A.
    };

    /**
     * @brief Stores data of a write command in every device whose PEC10 is valid.
     * @param byte1  Second command byte.
     * @param tx     Whole SPI frame.
     * @param length Frame length.
     */
    void handleWrite(std::uint8_t byte1, const std::uint8_t* tx, std::size_t length);

    /**
     * @brief Fills the response of a read command for every device.
     * @param byte1  Second command byte (selects the register group).
     * @param rx     Receive buffer of the SPI frame.
     * @param length Frame length.
     */
    void handleRead(std::uint8_t byte1, std::uint8_t* rx, std::size_t length) const;

    /**
     * @brief Builds the 6-byte content of a register group.
     * @param device Device state.
     * @param byte1  Second command byte (selects the register group).
     * @param out    Receives the register bytes.
     */
    static void fillRegister(const Device& device, std::uint8_t byte1,
                             std::array<std::uint8_t, adbms::kRegisterSize>& out);
    /// Increments the command counter (63 wraps to 1, like the real device).
    void incrementCounter();

    std::array<Device, config::kNumDevices> devices_{};  ///< Device states, index 0 = nearest MCU.
    std::uint8_t commandCounter_{0U};                    ///< Command counter of all devices.
    std::uint32_t commandPecErrors_{0U};                 ///< Commands rejected for bad PEC15.
    std::uint32_t wakeUps_{0U};                          ///< Number of wake-up calls.
    bool corruptResponses_{false};                       ///< Fault injection switch.
};

/**
 * @brief  The simulator instance used by the host platform (see HostPlatform.cpp).
 * @return Reference to a static simulator.
 */
SimulatedAdbms6832& hostSimulator();

}  // namespace bms::sim

#endif  // BMS_SIM_SIMULATED_ADBMS6832_HPP
