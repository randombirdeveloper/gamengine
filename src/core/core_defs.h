#ifndef CORE_CORE_DEFS_H
#define CORE_CORE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define COUNT_ZERO 0U
#define COUNT_ONE 1U
#define COUNT_TWO 2U

#define INDEX_FIRST ((size_t)0U)
#define INDEX_SECOND ((size_t)1U)
#define INDEX_STEP ((size_t)1U)

#define U32_ZERO ((uint32_t)0U)
#define U32_ONE ((uint32_t)1U)
#define U32_TWO ((uint32_t)2U)

#define U16_ZERO ((uint16_t)0U)
#define U16_ONE ((uint16_t)1U)

#define U64_ZERO ((uint64_t)0ULL)
#define U64_ONE ((uint64_t)1ULL)

#define I32_ZERO ((int32_t)0)
#define I64_ZERO ((int64_t)0LL)

#define SIZE_ZERO ((size_t)0U)
#define SIZE_ONE ((size_t)1U)
#define SIZE_TWO ((size_t)2U)

#define BYTE_ZERO ((uint8_t)0U)
#define BYTE_ONE ((uint8_t)1U)
#define BYTE_MASK_ALL ((uint8_t)0xFFU)
#define BYTE_BIT_COUNT 8U

#define FLOAT_ZERO 0.0F
#define DOUBLE_ZERO 0.0

#define CHAR_NULL_TERMINATOR '\0'

#define EXIT_CODE_SUCCESS 0
#define EXIT_CODE_FAILURE 1

#define CORE_ZERO_INIT {0}

#endif
