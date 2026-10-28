#ifndef TESTS_MEMORY_TEST_FREELIST_ALLOCATOR_DEFS_H
#define TESTS_MEMORY_TEST_FREELIST_ALLOCATOR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_FREELIST_SUITE_NAME "memory.freelist_allocator"
#define TEST_CASE_FL_SPLIT_AND_COALESCE "splits_aligned_blocks_and_coalesces_back_to_full_capacity"
#define TEST_CASE_FL_REALLOC_OOM_AND_GUARDS "handles_realloc_double_free_guard_and_oom_sweep"

#define TEST_FL_CAPACITY_BYTES ((size_t)2048U)
#define TEST_FL_TINY_INVALID_CAP ((size_t)8U)
#define TEST_FL_BLOCK_A_BYTES ((size_t)128U)
#define TEST_FL_BLOCK_B_BYTES ((size_t)256U)
#define TEST_FL_BLOCK_C_BYTES ((size_t)192U)
#define TEST_FL_FULL_SPAN_ALLOC ((size_t)1536U)
#define TEST_FL_FILL_BYTE ((uint8_t)0xA5U)

#endif
