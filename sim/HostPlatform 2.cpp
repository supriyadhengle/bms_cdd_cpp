/**
 * @file    HostPlatform.cpp
 * @brief   PC implementation of bms::platform: the AFE "hardware" is the simulator.
 */
#include "SimulatedAdbms6832.hpp"
#include "bms/Platform.hpp"

namespace bms::sim {

SimulatedAdbms6832& hostSimulator() {
    static SimulatedAdbms6832 simulator;  // static storage, created on first use
    return simulator;
}

}  // namespace bms::sim

namespace bms::platform {

ISpi& afeSpi() {
    return sim::hostSimulator();
}

}  // namespace bms::platform
