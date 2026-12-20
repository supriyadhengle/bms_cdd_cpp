/**
 * @file    Rte_BmsCdd.c
 * @brief   Recording mock of the BmsCdd RTE interface (PC builds only).
 */
#include "Rte_BmsCdd.h"

/** Values recorded from Rte_Write calls. */
static Rte_Stub_DataType rte_stubData;

Std_ReturnType Rte_Write_PpCellStats_MinCellVoltage(uint16 value) {
    rte_stubData.minCellVoltage = value;
    rte_stubData.writeCount++;
    return E_OK;
}

Std_ReturnType Rte_Write_PpCellStats_MaxCellVoltage(uint16 value) {
    rte_stubData.maxCellVoltage = value;
    rte_stubData.writeCount++;
    return E_OK;
}

Std_ReturnType Rte_Write_PpBmsFaults_FaultBits(uint32 value) {
    rte_stubData.faultBits = value;
    rte_stubData.writeCount++;
    return E_OK;
}

const Rte_Stub_DataType* Rte_Stub_Get(void) {
    return &rte_stubData;
}

void Rte_Stub_Reset(void) {
    const Rte_Stub_DataType empty = {0U, 0U, 0U, 0U};
    rte_stubData = empty;
}
