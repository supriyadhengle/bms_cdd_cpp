/**
 * @file    main.cpp
 * @brief   PC demo: runs the CDD against the simulated ADBMS6832 chain.
 *
 * Plays the role of the AUTOSAR BSW scheduler: calls BmsCdd_Init() once and
 * BmsCdd_MainFunction() cyclically, then prints what the RTE received.
 */
#include <iostream>

#include "Rte_BmsCdd.h"
#include "SimulatedAdbms6832.hpp"
#include "bms/BmsCdd.h"

namespace {

/**
 * @brief Calls the MainFunction @p cycles times and prints the RTE outputs.
 * @param cycles Number of scheduler cycles to run.
 */
void runCycles(int cycles) {
    for (int i = 0; i < cycles; ++i) {
        BmsCdd_MainFunction();
        const Rte_Stub_DataType* rte = Rte_Stub_Get();
        std::cout << "  cycle " << (i + 1) << ": min=" << rte->minCellVoltage
                  << " mV max=" << rte->maxCellVoltage << " mV faults=0x" << std::hex
                  << rte->faultBits << std::dec << '\n';
    }
}

}  // namespace

int main() {
    std::cout << "BMS CDD demo v" << BMSCDD_SW_MAJOR_VERSION << '.' << BMSCDD_SW_MINOR_VERSION
              << '.' << BMSCDD_SW_PATCH_VERSION << " (ADBMS6832 simulated)\n";

    BmsCdd_Init();
    std::cout << "All cells at 3300 mV:\n";
    runCycles(2);

    std::cout << "Device 0, cell 5 rises to 4250 mV (over-voltage, debounced over 3 cycles):\n";
    bms::sim::hostSimulator().setCellVoltage(0U, 5U, bms::CellVoltage{4250});
    runCycles(4);
    return 0;
}
