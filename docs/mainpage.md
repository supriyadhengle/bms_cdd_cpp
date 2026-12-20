# BMS CDD API documentation {#mainpage}

This is the generated reference for **BmsCdd**, an AUTOSAR Classic Complex Device
Driver (CDD) written in modern C++17. It reads cell voltages from a daisy chain of
Analog Devices **ADBMS6832** battery cell monitors, supervises them and reports to the
application through the RTE.

Where to start:

- **C interface for AUTOSAR:** BmsCdd.h (`BmsCdd_Init`, `BmsCdd_MainFunction`, getters)
- **AFE driver:** bms::Adbms6832Driver, built on bms::ISpi
- **Supervision:** bms::CellMonitor and bms::Debouncer
- **Protocol helpers:** Pec.hpp (PEC15 / PEC10) and Adbms6832Commands.hpp
- **PC simulation:** bms::sim::SimulatedAdbms6832

Design and architecture diagrams are in `docs/design.md` and `docs/architecture.md`
in the repository.
