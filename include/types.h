//============================================================================================
/**
 * @file    types.h
 * @brief   System type definitions, macros, and endianness handling.
 * @author  David Darras
 * @date    2025.12.03
 *
 * This header defines fixed-width integer types, bit manipulation macros,
 * memory alignment attributes, and utilities for handling Big Endian / Little Endian conversions.
 */
//============================================================================================

#ifndef ELF2ARCC_TYPES_H
#define ELF2ARCC_TYPES_H

#include <cstdint>

//--------------------------------------------------------------------------------------------
/**
 * @name    Unsigned Integers
 * @brief   Fixed-width unsigned integer definitions
 */
//--------------------------------------------------------------------------------------------
typedef uint8_t u8; ///< 8-bit unsigned integer
typedef uint16_t u16; ///< 16-bit unsigned integer
typedef uint32_t u32; ///< 32-bit unsigned integer
typedef uint64_t u64; ///< 64-bit unsigned integer


//--------------------------------------------------------------------------------------------
/**
 * @name    Signed Integers
 * @brief   Fixed-width signed integer definitions
 */
//--------------------------------------------------------------------------------------------
typedef int8_t s8; ///< 8-bit signed integer
typedef int16_t s16; ///< 16-bit signed integer
typedef int32_t s32; ///< 32-bit signed integer
typedef int64_t s64; ///< 64-bit signed integer

/* --- Internal Byte Swapping Helpers --- */

//--------------------------------------------------------------------------------------------
/**
 * @brief   Swaps bytes for a 16-bit value (Internal use).
 *
 * @param   x   The 16-bit value to swap.
 *
 * @return  The value with swapped bytes (0xAABB -> 0xBBAA).
 */
//--------------------------------------------------------------------------------------------
static inline u16 swap16(u16 x) {
  return ((x << 8) & 0xff00) | ((x >> 8) & 0x00ff);
}

//--------------------------------------------------------------------------------------------
/**
 * @brief   Swaps bytes for a 32-bit value (Internal use).
 *
 * @param   x   The 32-bit value to swap.
 *
 * @return  The value with reversed byte order.
 */
//--------------------------------------------------------------------------------------------
static inline u32 swap32(u32 x) {
  return ((x << 24) & 0xff000000) |
         ((x << 8) & 0x00ff0000) |
         ((x >> 8) & 0x0000ff00) |
         ((x >> 24) & 0x000000ff);
}

//--------------------------------------------------------------------------------------------
/**
 * @brief   Swaps bytes for a 64-bit value (Internal use).
 *
 * @param   x   The 64-bit value to swap.
 *
 * @return  The value with reversed byte order.
 */
//--------------------------------------------------------------------------------------------
static inline u64 swap64(u64 x) {
  return static_cast<u64>(swap32(x >> 32)) |
         (static_cast<u64>(swap32(x & 0xFFFFFFFF)) << 32);
}


/* --- Endianness Conversion Macros --- */

//--------------------------------------------------------------------------------------------
/**
 * @name    Endianness Conversion
 * @brief   Macros to convert specific endianness to Host CPU endianness.
 *
 * - `be_` prefixes handle Big Endian data.
 * - `le_` prefixes handle Little Endian data.
 */
//--------------------------------------------------------------------------------------------

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
// Host is Little Endian (e.g., x86, ARM)

/** @brief Converts Big Endian 64-bit value to Host (swaps bytes). */
#define be_dword(a) swap64(a)
/** @brief Converts Big Endian 32-bit value to Host (swaps bytes). */
#define be_word(a)  swap32(a)
/** @brief Converts Big Endian 16-bit value to Host (swaps bytes). */
#define be_hword(a) swap16(a)

/** @brief Converts Little Endian 64-bit value to Host (no-op). */
#define le_dword(a) (a)
/** @brief Converts Little Endian 32-bit value to Host (no-op). */
#define le_word(a)  (a)
/** @brief Converts Little Endian 16-bit value to Host (no-op). */
#define le_hword(a) (a)

#elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
// Host is Big Endian (e.g., PowerPC, old Mainframes)

/** @brief Converts Big Endian 64-bit value to Host (no-op). */
#define be_dword(a) (a)
/** @brief Converts Big Endian 32-bit value to Host (no-op). */
#define be_word(a)  (a)
/** @brief Converts Big Endian 16-bit value to Host (no-op). */
#define be_hword(a) (a)

/** @brief Converts Little Endian 64-bit value to Host (swaps bytes). */
#define le_dword(a) swap64(a)
/** @brief Converts Little Endian 32-bit value to Host (swaps bytes). */
#define le_word(a)  swap32(a)
/** @brief Converts Little Endian 16-bit value to Host (swaps bytes). */
#define le_hword(a) swap16(a)

#else
#error "What's the endianness of the platform you're targeting?"
#endif

#endif // ELF2ARCC_TYPES_H
