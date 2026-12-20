# Architecture: how BmsCdd talks to the RTE, the application and the ADBMS6832

GitHub renders the diagrams below automatically (they are written in
[Mermaid](https://mermaid.js.org/)). In VS Code, install the
"Markdown Preview Mermaid Support" extension to see them locally.

## 1. Layered view

BmsCdd is an AUTOSAR Classic **Complex Device Driver**: it sits beside the
standard BSW, talks to hardware directly through the SPI MCAL, and exposes its
results to application software components (SWCs) through the RTE.

```mermaid
flowchart TB
    subgraph APP["Application layer (C, AUTOSAR SWCs)"]
        SWC1["BatteryStateSwc<br/>(SOC, limits)"]
        SWC2["ContactorSwc"]
    end

    RTE[["RTE<br/>(generated from ARXML; mocked in stubs/autosar)"]]

    subgraph BSW["Basic software"]
        SCHED["BSW Scheduler / OS task<br/>calls BmsCdd_MainFunction every 100 ms"]
        DEM["DEM<br/>(diagnostic events)"]
        subgraph CDD["BmsCdd (this repository)"]
            ADAPTER["C adapter<br/>src/adapter/BmsCdd.cpp<br/>extern &quot;C&quot; API"]
            subgraph CORE["C++17 core (no heap, no exceptions, no RTTI)"]
                MON["CellMonitor<br/>+ Debouncer"]
                DRV["Adbms6832Driver<br/>(PEC15/PEC10, counter)"]
                IAFE{{"IAfeDriver"}}
                ISPI{{"ISpi"}}
            end
        end
        SPI["MCAL Spi driver"]
    end

    HW["ADBMS6832 #0 ⇄ isoSPI ⇄ ADBMS6832 #1 ..."]
    SIM["SimulatedAdbms6832<br/>(PC builds and tests)"]

    SWC1 -- "Rte_Read" --> RTE
    SWC2 -- "Rte_Read" --> RTE
    ADAPTER -- "Rte_Write_PpCellStats_*<br/>Rte_Write_PpBmsFaults_FaultBits" --> RTE
    ADAPTER -- "Dem_SetEventStatus" --> DEM
    SCHED -- "BmsCdd_Init / BmsCdd_MainFunction" --> ADAPTER
    ADAPTER --> MON
    ADAPTER --> DRV
    DRV -. implements .-> IAFE
    DRV --> ISPI
    ISPI -. "ECU build" .-> SPI
    ISPI -. "PC build" .-> SIM
    SPI --> HW
```

Rules that keep this testable:

- Only `src/adapter/BmsCdd.cpp` includes AUTOSAR headers (`Rte_BmsCdd.h`, `Dem.h`).
- The C++ core depends on interfaces (`ISpi`, `IAfeDriver`), never on the MCAL.
- Which `ISpi` is used is decided at link time by `bms::platform::afeSpi()`.

## 2. Cyclic sequence: one `BmsCdd_MainFunction` call

```mermaid
sequenceDiagram
    participant S as BSW Scheduler
    participant A as BmsCdd adapter (C API)
    participant D as Adbms6832Driver
    participant P as ISpi (MCAL or simulator)
    participant M as CellMonitor
    participant R as RTE
    participant E as DEM

    S->>A: BmsCdd_MainFunction()
    A->>D: readCellVoltages(pack)
    D->>P: wakeUp()
    D->>P: SNAP (freeze results)
    loop register groups A..F
        D->>P: RDCVx + PEC15
        P-->>D: 6 data bytes + PEC10 + counter, per device
        D->>D: check PEC10 and command counter, code to mV
    end
    D->>P: UNSNAP
    D-->>A: AfeStatus
    A->>M: reportCommunication(ok)
    alt status Ok
        A->>M: evaluate(pack)
        M-->>A: min / max / average
        A->>R: Rte_Write_PpCellStats_MinCellVoltage / MaxCellVoltage
    end
    A->>R: Rte_Write_PpBmsFaults_FaultBits
    A->>E: Dem_SetEventStatus(OV / UV / AFE_COMM)
```

## 3. Start-up sequence: `BmsCdd_Init`

```mermaid
sequenceDiagram
    participant EcuM as EcuM / BswM
    participant A as BmsCdd adapter
    participant D as Adbms6832Driver
    participant P as ISpi

    EcuM->>A: BmsCdd_Init()
    A->>A: create context in static memory (std::optional::emplace)
    A->>D: init()
    D->>P: wakeUp()
    D->>P: SRST (soft reset, counter = 0)
    D->>P: WRCFGA + data + PEC10 (REFON = 1)
    D->>P: RDCFGA (read back to prove every device answers)
    D->>P: ADCV with CONT + RD (continuous C-ADC and S-ADC)
    D-->>A: AfeStatus
```

## 4. Class view

```mermaid
classDiagram
    class ISpi {
        <<interface>>
        +wakeUp()
        +transfer(tx, rx, length)
    }
    class IAfeDriver {
        <<interface>>
        +init() AfeStatus
        +readCellVoltages(PackVoltages&) AfeStatus
    }
    class Adbms6832Driver {
        -ISpi& spi_
        -uint8 commandCounter_
        +init() AfeStatus
        +readCellVoltages(PackVoltages&) AfeStatus
    }
    class SimulatedAdbms6832 {
        +setCellVoltage(device, cell, v)
        +setCorruptResponses(bool)
    }
    class CellMonitor {
        +evaluate(PackVoltages) CellStatistics
        +reportCommunication(bool)
        +faults() FaultFlags
    }
    class Debouncer~N~ {
        +update(bool) bool
    }
    class CellVoltage {
        +mv() int32
    }
    IAfeDriver <|.. Adbms6832Driver
    ISpi <|.. SimulatedAdbms6832
    Adbms6832Driver --> ISpi : uses
    CellMonitor *-- Debouncer~N~ : 3x
    Adbms6832Driver ..> CellVoltage
    CellMonitor ..> CellVoltage
```

## 5. SPI frame for a read command with 2 devices

```
 byte:  0      1      2     3     4..9          10        11       12..17        18        19
      +------+------+-----+-----+-------------+---------+--------+-------------+---------+--------+
 MOSI | CMD0 | CMD1 |  PEC15    |  0xFF ...                                                      |
 MISO |  --  |  --  |  --  --   | dev0 data x6| CC|PEC  | PEC lo | dev1 data x6| CC|PEC  | PEC lo |
      +------+------+-----+-----+-------------+---------+--------+-------------+---------+--------+
 CC|PEC = command counter in bits 7..2, PEC10 bits 9..8 in bits 1..0
```
