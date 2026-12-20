/**
 * @file    ISpi.hpp
 * @brief   Abstract SPI interface used by the AFE driver.
 *
 * On the ECU this is implemented by a thin wrapper around the AUTOSAR MCAL
 * Spi module (Spi_WriteIB / Spi_SyncTransmit / Spi_ReadIB). On the PC it is
 * implemented by the ADBMS6832 simulator or by a test fake, which is what
 * makes the driver unit-testable without hardware.
 */
#ifndef BMS_ISPI_HPP
#define BMS_ISPI_HPP

#include <cstddef>
#include <cstdint>

namespace bms {

/**
 * @brief Full-duplex SPI port connected to the isoSPI bridge of the AFE chain.
 */
class ISpi {
  public:
    ISpi() = default;
    ISpi(const ISpi&) = delete;
    ISpi& operator=(const ISpi&) = delete;
    ISpi(ISpi&&) = delete;
    ISpi& operator=(ISpi&&) = delete;
    virtual ~ISpi() = default;

    /**
     * @brief Wakes up every device of the isoSPI daisy chain (sends a dummy byte / toggles CS).
     */
    virtual void wakeUp() = 0;

    /**
     * @brief Exchanges @p length bytes with chip select held low for the whole transfer.
     * @param tx      Bytes to send (must hold @p length bytes).
     * @param rx      Buffer for received bytes (must hold @p length bytes).
     * @param length  Number of bytes to transfer.
     */
    virtual void transfer(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) = 0;
};

}  // namespace bms

#endif  // BMS_ISPI_HPP
