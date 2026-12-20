/**
 * @file    Dem.c
 * @brief   Recording mock of Dem_SetEventStatus (PC builds only).
 */
#include "Dem.h"

/** Last status reported per event. */
static Dem_EventStatusType dem_lastStatus[DEM_STUB_MAX_EVENTS];

Std_ReturnType Dem_SetEventStatus(Dem_EventIdType EventId, Dem_EventStatusType EventStatus) {
    Std_ReturnType result = E_NOT_OK;
    if (EventId < DEM_STUB_MAX_EVENTS) {
        dem_lastStatus[EventId] = EventStatus;
        result = E_OK;
    }
    return result;
}

Dem_EventStatusType Dem_Stub_GetLastStatus(Dem_EventIdType EventId) {
    Dem_EventStatusType status = DEM_EVENT_STATUS_PASSED;
    if (EventId < DEM_STUB_MAX_EVENTS) {
        status = dem_lastStatus[EventId];
    }
    return status;
}

void Dem_Stub_Reset(void) {
    for (uint32 i = 0U; i < DEM_STUB_MAX_EVENTS; i++) {
        dem_lastStatus[i] = DEM_EVENT_STATUS_PASSED;
    }
}
