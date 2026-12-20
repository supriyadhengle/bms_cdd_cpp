/**
 * @file    Std_Types.h
 * @brief   Minimal stand-in for the AUTOSAR Std_Types.h / Platform_Types.h.
 *
 * On a real ECU this file comes from the AUTOSAR BSW vendor. It is here only
 * so the project builds and runs on a PC.
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>

typedef uint8_t uint8;        /**< AUTOSAR unsigned 8-bit type. */
typedef uint16_t uint16;      /**< AUTOSAR unsigned 16-bit type. */
typedef uint32_t uint32;      /**< AUTOSAR unsigned 32-bit type. */
typedef uint8 Std_ReturnType; /**< AUTOSAR standard return type. */

#ifndef E_OK
#define E_OK ((Std_ReturnType)0x00U) /**< Function succeeded. */
#endif
#ifndef E_NOT_OK
#define E_NOT_OK ((Std_ReturnType)0x01U) /**< Function failed. */
#endif

#endif /* STD_TYPES_H */
