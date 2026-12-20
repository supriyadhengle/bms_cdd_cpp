# BmsCdd: AUTOSAR Complex Device Driver for the ADBMS6832 in modern C++

<!-- Replace YOUR-USER and YOUR-REPO with your GitHub user name and repository name -->
[![CI](https://github.com/YOUR-USER/YOUR-REPO/actions/workflows/ci.yml/badge.svg)](https://github.com/YOUR-USER/YOUR-REPO/actions/workflows/ci.yml)

BmsCdd is a **Battery Management System Complex Device Driver** for AUTOSAR Classic.
It reads up to 18 cell voltages per device from a daisy chain of **Analog Devices
ADBMS6832** cell monitors over SPI / isoSPI, detects over-voltage, under-voltage and
communication faults, and reports them to the application through the **RTE** and to
diagnostics through the **DEM**.

The core is written in **C++17** with embedded rules (no heap, no exceptions, no RTTI)
and exposed to the C-based AUTOSAR stack through an `extern "C"` API. Everything runs and
is unit tested on a PC thanks to a simulated ADBMS6832 chain, and the production code
cross-compiles for an ARM Cortex-M4 in under 3 KB of flash.

## Features

- ADBMS6832 driver: command frames with PEC15, register reads with PEC10 and command-counter check
- Cell statistics (min, max, average, position) and debounced OV / UV / communication faults
- AUTOSAR C interface: `BmsCdd_Init`, `BmsCdd_MainFunction`, `BmsCdd_GetCellVoltage`, `BmsCdd_GetFaults`
- Mock RTE and DEM so the full chain App ⇄ RTE ⇄ CDD ⇄ AFE runs on a laptop
- 34 GoogleTest unit tests, each runnable on its own
- Doxygen API docs for every function, design document and architecture diagrams
- GitHub Actions CI: GCC/Clang/Apple clang builds, clang-format, clang-tidy, cppcheck,
  sanitizers, coverage, Doxygen, ARM cross-compile

## Folder structure

```
bms-cdd-cpp/
├── .github/workflows/ci.yml   CI pipeline (9 jobs, see docs/ci-plan.md)
├── .vscode/                   Recommended VS Code extensions and settings
├── app/main.cpp               PC demo: plays the BSW scheduler and prints RTE values
├── cmake/arm-none-eabi.cmake  Toolchain file for the ARM cross-build
├── docs/
│   ├── architecture.md        Diagrams: layers, CDD ⇄ RTE ⇄ application, sequences, classes
│   ├── design.md              Requirements, design decisions, protocol, error handling
│   ├── ci-plan.md             CI/CD build plan: every job explained
│   └── mainpage.md            Front page of the Doxygen docs
├── include/bms/               Public headers (all documented with Doxygen)
│   ├── BmsCdd.h               C API used by AUTOSAR (the CDD's "front door")
│   ├── Config.hpp             Cell count, devices, thresholds
│   ├── Types.hpp              Strong types (CellVoltage), AfeStatus
│   ├── ISpi.hpp               SPI interface (MCAL wrapper or simulator)
│   ├── IAfeDriver.hpp         AFE driver interface
│   ├── Adbms6832Commands.hpp  Opcodes, register layout, code-to-mV conversion
│   ├── Adbms6832Driver.hpp    ADBMS6832 daisy-chain driver
│   ├── Pec.hpp                PEC15 / PEC10 (compile-time tables)
│   ├── Debouncer.hpp          Template fault debouncer
│   ├── CellMonitor.hpp        Statistics and OV/UV supervision
│   └── Platform.hpp           Link-time hook that provides the SPI port
├── src/
│   ├── adapter/BmsCdd.cpp     extern "C" API → C++ core, RTE and DEM calls
│   ├── afe/                   Adbms6832Driver.cpp, Pec.cpp
│   └── core/                  CellMonitor.cpp
├── sim/                       Simulated ADBMS6832 chain + host platform (PC only)
├── stubs/autosar/             Std_Types.h, Rte_BmsCdd.h/.c, Dem.h/.c stand-ins (PC only)
├── tests/                     GoogleTest unit tests, one file per unit
├── CMakeLists.txt             Build script
├── CMakePresets.json          Ready-made builds: debug, release, asan, coverage, arm
├── Doxyfile                   Doxygen configuration
├── .clang-format / .clang-tidy  Formatting and static-analysis rules
└── .gitignore
```

## Quick start on macOS

One-time setup (if not done yet):

```bash
xcode-select --install          # Apple clang, git
brew install cmake              # build system
brew install doxygen            # optional: API docs
```

Build, run the tests and the demo:

```bash
cmake --preset debug            # configure (downloads GoogleTest the first time)
cmake --build --preset debug    # compile
ctest --preset debug            # run all 34 tests
./build/debug/bms_demo          # run the demo
```

## Running tests one by one

Each GoogleTest `TEST` is registered as its own CTest test, named `Suite.Test`.

```bash
# list all tests
ctest --test-dir build/debug -N

# run exactly one test
ctest --test-dir build/debug -R "^Pec15.KnownVector$" --output-on-failure

# run every test of one suite
ctest --test-dir build/debug -R "CellMonitor\."

# or call the test program directly with a GoogleTest filter
./build/debug/tests/bms_unit_tests --gtest_filter=Adbms6832Driver.ReadsAllCellVoltages
./build/debug/tests/bms_unit_tests --gtest_filter='Debouncer.*'
./build/debug/tests/bms_unit_tests --gtest_list_tests
```

In VS Code, install the recommended **C++ TestMate** extension: every test then appears in
the Testing panel with a ▶ button to run or debug it on its own.

| Test file | Suite | What it covers |
| --- | --- | --- |
| `tests/test_Types.cpp` | `CellVoltage` | Strong type behaviour |
| `tests/test_Pec.cpp` | `Pec15`, `Pec10` | CRC tables and known vectors |
| `tests/test_Debouncer.cpp` | `Debouncer` | Set / clear after N samples |
| `tests/test_CellMonitor.cpp` | `CellMonitor` | Statistics, OV / UV / comm faults |
| `tests/test_Adbms6832Driver.cpp` | `Adbms6832Driver` | Driver vs simulator, and a GoogleMock SPI mock |
| `tests/test_BmsCddAdapter.cpp` | `BmsCddAdapter` | C API end to end: RTE and DEM outputs |

## Documentation

```bash
doxygen Doxyfile                # or: cmake --build --preset debug --target docs
open docs/html/index.html
```

- [Design document](docs/design.md)
- [Architecture: CDD ⇄ RTE ⇄ application](docs/architecture.md)
- [CI/CD build plan](docs/ci-plan.md)

## Other builds

```bash
cmake --preset release && cmake --build --preset release && ctest --preset release
cmake --preset asan    && cmake --build --preset asan    && ctest --preset asan   # sanitizers
cmake --preset arm     && cmake --build --preset arm     # needs: brew install --cask gcc-arm-embedded
```

## Important note on ADBMS6832 values

Opcodes, PEC parameters and the voltage formula come from the BSD-licensed
[foxBMS 2](https://github.com/foxBMS/foxbms-2) driver for the ADES1830, which shares the
ADBMS683x command set. Confirm them against the official ADBMS6832 data sheet (from
Analog Devices, on request) before connecting real hardware.

## Licence

Add a licence of your choice (for example MIT) before making the repository public.
