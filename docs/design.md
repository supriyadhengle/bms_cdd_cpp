# BmsCdd design document

| | |
| --- | --- |
| Component | BmsCdd, AUTOSAR Classic Complex Device Driver |
| AFE | Analog Devices ADBMS6832 (18 cells per device, isoSPI daisy chain) |
| Language | C++17 core, C interface; host build with GCC / Clang |
| Version | 0.1.0 |

## 1. Purpose

BmsCdd measures every cell voltage of a high-voltage battery through a chain of
ADBMS6832 cell monitors, detects over-voltage, under-voltage and communication
faults, and publishes the results to the application through the RTE and to
diagnostics through the DEM.

A CDD is used (instead of standard BSW) because AUTOSAR has no standard module
for battery cell monitors, and the chip's protocol and timing are specific.

## 2. Requirements (initial set)

| ID | Requirement | Verified by |
| --- | --- | --- |
| BMS-REQ-001 | Read all 18 cell voltages of every device in each MainFunction cycle. | `Adbms6832Driver.ReadsAllCellVoltages` |
| BMS-REQ-002 | Reject any frame whose PEC10 is wrong. | `Adbms6832Driver.DetectsCorruptedResponse` |
| BMS-REQ-003 | Track the device command counter to detect lost or repeated commands. | `Adbms6832Driver.CommandCounterStaysInSync` |
| BMS-REQ-004 | Set the OV fault when any cell is above 4200 mV for 3 consecutive cycles. | `CellMonitor.DetectsOverVoltageAfterDebounce` |
| BMS-REQ-005 | Set the UV fault when any cell is below 2800 mV for 3 consecutive cycles. | `CellMonitor.DetectsUnderVoltageAfterDebounce` |
| BMS-REQ-006 | Set the AFE communication fault after 3 consecutive failed reads. | `BmsCddAdapter.CommunicationLossSetsAfeFault` |
| BMS-REQ-007 | Publish min / max cell voltage and the fault mask through the RTE every cycle. | `BmsCddAdapter.WritesMinMaxToRte` |
| BMS-REQ-008 | Report OV, UV and AFE faults to the DEM. | `BmsCddAdapter.OverVoltageReachesRteAndDem` |
| BMS-REQ-009 | Use no dynamic memory, exceptions or RTTI in production code. | Compiler flags `-fno-exceptions -fno-rtti`, review |

Thresholds and counts live in `include/bms/Config.hpp`.

## 3. Software architecture

See [architecture.md](architecture.md) for diagrams. Summary:

| Layer | Files | Responsibility |
| --- | --- | --- |
| C adapter | `src/adapter/BmsCdd.cpp`, `include/bms/BmsCdd.h` | AUTOSAR entry points, RTE and DEM calls, owns all objects |
| Monitoring | `src/core/CellMonitor.cpp`, `include/bms/Debouncer.hpp` | Statistics, debounced fault flags |
| AFE driver | `src/afe/Adbms6832Driver.cpp`, `src/afe/Pec.cpp` | Command frames, PEC, counter, raw code conversion |
| Interfaces | `include/bms/ISpi.hpp`, `include/bms/IAfeDriver.hpp` | Decouple logic from hardware |
| Simulation | `sim/` | Behaves like an ADBMS6832 chain on the PC |
| AUTOSAR stubs | `stubs/autosar/` | Std_Types, RTE and DEM stand-ins for PC builds |

## 4. Key design decisions

1. **C at the boundary, C++ inside.** The RTE and BSW are C. The adapter exposes
   `extern "C"` functions; the C++ core never includes AUTOSAR headers. This is how
   C++ is integrated into Classic AUTOSAR stacks in practice.
2. **Dependency injection instead of global hardware access.** The driver receives an
   `ISpi&`. On the ECU it is an MCAL wrapper; on the PC it is the simulator or a mock.
3. **Static memory only.** The adapter keeps its objects in a `std::optional<CddContext>`
   in static storage. `emplace()` constructs in place, so there is no heap use.
4. **No exceptions.** Errors are returned as `bms::AfeStatus` values.
5. **Strong types.** `bms::CellVoltage` has an explicit constructor so raw integers and
   other units cannot be mixed up silently.
6. **Compile-time work.** PEC lookup tables are generated with `constexpr` and checked
   with `static_assert`, so they cost no start-up time and cannot be mistyped.
7. **Debounced faults.** A fault needs N consecutive bad samples to set and N good samples
   to clear, so single noisy readings do not trip the system.

## 5. ADBMS6832 protocol summary

- Command: 2 bytes + PEC15 (CRC-15, polynomial 0x4599, seed 0x0010, sent shifted left 1).
- Register access: 6 data bytes per device + 2 bytes holding the 6-bit command counter and PEC10
  (CRC-10, polynomial 0x48F, seed 0x0010, computed over the data and the counter).
- Counter: increments on write and action commands (not reads); 63 wraps to 1; reset to 0 by SRST/RSTCC.
- Voltage: signed 16-bit code, V = code x 150 uV + 1.5 V.
- Opcodes: see `include/bms/Adbms6832Commands.hpp`.

Source of these values: the BSD-licensed foxBMS 2 driver for the ADES1830, which shares
the ADBMS683x command set. **Confirm them against the official ADBMS6832 data sheet**
(available from Analog Devices on request) before connecting real hardware.

## 6. Error handling

| Error | Detection | Reaction |
| --- | --- | --- |
| Corrupted response | PEC10 mismatch | Cycle result discarded, `AfeCommunication` debounced, DEM event |
| Lost / repeated command | Command counter mismatch | Same as above |
| Cell over / under voltage | Threshold compare | Debounced fault bit, RTE fault mask, DEM event |
| API misuse | Argument checks in `BmsCdd_GetCellVoltage` | Returns `E_NOT_OK` (a real CDD also reports to DET) |

## 7. Coding rules

- C++17, `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror`.
- clang-tidy with C++ Core Guidelines, CERT and readability checks (`.clang-tidy`).
- Formatting by clang-format (`.clang-format`).
- MISRA C++:2023 / AUTOSAR C++14 are the target guidelines; deviations will be listed in
  `docs/misra-deviations.md` (roadmap day 48).

## 8. Planned extensions (follow the roadmap)

| Roadmap week | Feature |
| --- | --- |
| 4 | GPIO temperatures (ADAX / RDAUXx), NTC conversion |
| 5 | Balancing state machine using WRPWMA / WRPWMB, MUTE / UNMUTE |
| 5 | C-ADC vs S-ADC plausibility check (RDSVx) |
| 6 | SOC estimator (coulomb counting + OCV table) |
| 7 | Open-wire detection (ADCV OW bits), ARM cross-build in CI, releases |
