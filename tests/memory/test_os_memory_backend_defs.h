#ifndef TESTS_MEMORY_TEST_OS_MEMORY_BACKEND_DEFS_H
#define TESTS_MEMORY_TEST_OS_MEMORY_BACKEND_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_OS_MEMORY_SUITE_NAME "memory.os_memory_backend"
#define TEST_CASE_OS_ALIGNMENTS_AND_REALLOC "allocates_exact_alignments_up_to_4096_and_reallocs"
#define TEST_CASE_OS_GUARD_AND_ERROR_CHECKS "detects_size_mismatch_and_rejects_invalid_args"

#define TEST_OS_BLOCK_SMALL_BYTES ((size_t)37U)
#define TEST_OS_BLOCK_LARGE_BYTES ((size_t)128U)
#define TEST_OS_WRONG_FREE_BYTES ((size_t)16U)
#define TEST_OS_FILL_MARKER ((uint8_t)0xC3U)

#endif
