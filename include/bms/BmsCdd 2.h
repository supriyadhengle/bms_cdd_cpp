/**
 * @file    BmsCdd.h
 * @brief   C interface of the BMS Complex Device Driver.
 *
 * This is the only header the AUTOSAR side (RTE, BSW scheduler, C SWCs) needs.
 * It is plain C so that the C++ implementation can be linked into a Classic
 * AUTOSAR stack. The functions are implemented in src/adapter/BmsCdd.cpp.
 */
#ifndef BMS_CDD_H
#define BMS_CDD_H

#include "Std_Types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BMSCDD_SW_MAJOR_VERSION (0U) /**< Major software version. */
#define BMSCDD_SW_MINOR_VERSION (1U) /**< Minor software version. */
#define BMSCDD_SW_PATCH_VERSION (0U) /**< Patch software version. */

/** Fault bit: at least one cell over-voltage. */
#define BMSCDD_FAULT_CELL_OV (0x01UL)
/** Fault bit: at least one cell under-voltage. */
#define BMSCDD_FAULT_CELL_UV (0x02UL)
/** Fault bit: AFE communication error. */
#define BMSCDD_FAULT_AFE_COMM (0x04UL)

/**
 * @brief Initialises the CDD and the ADBMS6832 chain. Call once from EcuM / BswM.
 */
void BmsCdd_Init(void);

/**
 * @brief Cyclic function, called by the BSW scheduler (e.g. every 100 ms).
 *
 * Reads all cell voltages, evaluates faults and writes results to the RTE.
 */
void BmsCdd_MainFunction(void);

/**
 * @brief  Returns the last measured voltage of one cell.
 * @param  device  Device index in the daisy chain (0 = closest to the MCU).
 * @param  cell    Cell index within the device (0..17).
 * @param  voltageMv Receives the voltage in mV.
 * @return E_OK, or E_NOT_OK for invalid arguments or before BmsCdd_Init().
 */
Std_ReturnType BmsCdd_GetCellVoltage(uint8 device, uint8 cell, uint16* voltageMv);

/**
 * @brief  Returns the active faults as BMSCDD_FAULT_* bits.
 * @return Fault bit mask.
 */
uint32 BmsCdd_GetFaults(void);

#ifdef __cplusplus
}
#endif

#endif /* BMS_CDD_H */
