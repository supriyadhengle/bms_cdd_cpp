/**
 * @file    Rte_BmsCdd.h
 * @brief   Mock of the RTE interface generated for the BmsCdd component.
 *
 * On a real ECU the RTE generator creates this header from the ARXML
 * description of the CDD's ports. Here it is hand-written and the
 * implementation (Rte_BmsCdd.c) simply records the last written values so
 * that unit tests can check them.
 */
#ifndef RTE_BMSCDD_H
#define RTE_BMSCDD_H

#include "Std_Types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Provide port PpCellStats, data element MinCellVoltage (mV).
 * @param  value Lowest cell voltage in mV.
 * @return E_OK.
 */
Std_ReturnType Rte_Write_PpCellStats_MinCellVoltage(uint16 value);

/**
 * @brief  Provide port PpCellStats, data element MaxCellVoltage (mV).
 * @param  value Highest cell voltage in mV.
 * @return E_OK.
 */
Std_ReturnType Rte_Write_PpCellStats_MaxCellVoltage(uint16 value);

/**
 * @brief  Provide port PpBmsFaults, data element FaultBits (BMSCDD_FAULT_* mask).
 * @param  value Fault bit mask.
 * @return E_OK.
 */
Std_ReturnType Rte_Write_PpBmsFaults_FaultBits(uint32 value);

/* ---------- Test helpers (not part of a real RTE) ---------- */

/** Values last written through the RTE, for test inspection. */
typedef struct {
    uint16 minCellVoltage; /**< Last MinCellVoltage written. */
    uint16 maxCellVoltage; /**< Last MaxCellVoltage written. */
    uint32 faultBits;      /**< Last FaultBits written. */
    uint32 writeCount;     /**< Number of Rte_Write calls since reset. */
} Rte_Stub_DataType;

/** @brief Returns the recorded values. @return Pointer to the recorded data. */
const Rte_Stub_DataType* Rte_Stub_Get(void);

/** @brief Clears all recorded values. */
void Rte_Stub_Reset(void);

#ifdef __cplusplus
}
#endif

#endif /* RTE_BMSCDD_H */
