#ifndef TESTS_MEMORY_TEST_ALLOCATOR_DEFS_H
#define TESTS_MEMORY_TEST_ALLOCATOR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_ALLOCATOR_SUITE_NAME "memory.allocator"
#define TEST_CASE_ALLOC_OVERFLOW_MATH "checked_alignment_addition_and_multiplication_guard_overflow"
#define TEST_CASE_ALLOC_VTABLE_DISPATCH "alloc_zeroed_array_realloc_and_free_guards"

#define TEST_ALLOC_NON_POW2_THREE ((size_t)3U)
#define TEST_ALLOC_NON_POW2_SIX ((size_t)6U)
#define TEST_ALLOC_TOO_LARGE_ALIGN ((size_t)8192U)
#define TEST_ALLOC_UNALIGNED_SEVEN ((size_t)7U)
#define TEST_ALLOC_ALIGNED_SIXTEEN ((size_t)16U)
#define TEST_ALLOC_COUNT_EIGHT ((size_t)8U)
#define TEST_ALLOC_STRIDE_EIGHT ((size_t)8U)
#define TEST_ALLOC_TOTAL_SIXTY_FOUR ((size_t)64U)
#define TEST_ALLOC_GROWN_ONE_TWENTY_EIGHT ((size_t)128U)
#define TEST_ALLOC_PATTERN_BYTE ((uint8_t)0x5AU)

#endif
