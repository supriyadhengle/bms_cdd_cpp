/**
 * @file    Platform.hpp
 * @brief   Link-time hook that provides the SPI port to the CDD.
 *
 * Each target links exactly one implementation:
 * - ECU build: a wrapper around the AUTOSAR MCAL Spi driver.
 * - PC build:  sim/HostPlatform.cpp, which returns the ADBMS6832 simulator.
 */
#ifndef BMS_PLATFORM_HPP
#define BMS_PLATFORM_HPP

#include "bms/ISpi.hpp"

namespace bms::platform {

/**
 * @brief  Returns the SPI port connected to the AFE daisy chain.
 * @return Reference to an object with static storage duration.
 */
ISpi& afeSpi();

}  // namespace bms::platform

#endif  // BMS_PLATFORM_HPP
