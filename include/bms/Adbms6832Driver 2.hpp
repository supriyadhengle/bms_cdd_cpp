/**
 * @file    Adbms6832Driver.hpp
 * @brief   Driver for a daisy chain of Analog Devices ADBMS6832 cell monitors.
 */
#ifndef BMS_ADBMS6832_DRIVER_HPP
#define BMS_ADBMS6832_DRIVER_HPP

#include <array>
#include <cstdint>

#include "bms/Adbms6832Commands.hpp"
#include "bms/IAfeDriver.hpp"
#include "bms/ISpi.hpp"

namespace bms {

/**
 * @brief Talks to N ADBMS6832 devices over SPI / isoSPI.
 *
 * Responsibilities:
 * - build command frames with PEC15,
 * - check PEC10 and the command counter of every received data block,
 * - convert raw codes to millivolts.
 *
 * The driver owns no hardware; it receives an @ref ISpi by reference
 * (dependency injection), so tests can pass a fake.
 */
class Adbms6832Driver final : public IAfeDriver {
  public:
    /**
     * @brief Creates the driver.
     * @param spi SPI port connected to the first device of the chain. Must outlive the driver.
     */
    explicit Adbms6832Driver(ISpi& spi);

    /// @copydoc IAfeDriver::init
    AfeStatus init() override;

    /// @copydoc IAfeDriver::readCellVoltages
    AfeStatus readCellVoltages(PackVoltages& out) override;

    /**
     * @brief  Command counter value the driver expects the devices to report.
     * @return Expected counter (0..63).
     */
    [[nodiscard]] std::uint8_t expectedCommandCounter() const { return commandCounter_; }

  private:
    /// Raw 6-byte register contents of every device.
    using RegisterData =
        std::array<std::array<std::uint8_t, adbms::kRegisterSize>, config::kNumDevices>;

    /**
     * @brief  Sends a command without data.
     * @param  cmd Command to send.
     */
    void sendCommand(const adbms::Command& cmd);

    /**
     * @brief  Writes the same 6-byte register value to every device.
     * @param  cmd  Write command (dataLength must be 6).
     * @param  data Register value.
     */
    void writeRegister(const adbms::Command& cmd,
                       const std::array<std::uint8_t, adbms::kRegisterSize>& data);

    /**
     * @brief  Reads one register group from every device and checks PEC10 and counter.
     * @param  cmd Read command (dataLength must be 6).
     * @param  out Receives the register data of each device.
     * @return AfeStatus::Ok or the first error found.
     */
    AfeStatus readRegister(const adbms::Command& cmd, RegisterData& out);

    /**
     * @brief  Fills the 4-byte command frame (command + PEC15) at the start of @p frame.
     * @param  cmd   Command.
     * @param  frame Destination, at least 4 bytes.
     */
    static void buildCommandFrame(const adbms::Command& cmd, std::uint8_t* frame);

    /**
     * @brief Updates the expected command counter after a command was sent.
     * @param cmd Command that was sent.
     */
    void onCommandSent(const adbms::Command& cmd);

    ISpi& spi_;                        ///< SPI port of the daisy chain.
    std::uint8_t commandCounter_{0U};  ///< Counter value the devices should report.
    bool initialized_{false};          ///< True after a successful init().
};

}  // namespace bms

#endif  // BMS_ADBMS6832_DRIVER_HPP
