#ifndef TESTS_MEMORY_TEST_LINEAR_ARENA_DEFS_H
#define TESTS_MEMORY_TEST_LINEAR_ARENA_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_LINEAR_ARENA_SUITE_NAME "memory.linear_arena"
#define TEST_CASE_ARENA_ALIGN_AND_MARKERS "handles_16_32_64_alignments_and_marker_rollback"
#define TEST_CASE_ARENA_REALLOC_AND_EXTERNAL "supports_inplace_realloc_and_external_buffer_mode"
#define TEST_CASE_ARENA_OOM_AND_GUARDS "rejects_invalid_arguments_and_passes_oom_sweep"

#define TEST_ARENA_CAP_BYTES ((size_t)512U)
#define TEST_ARENA_SMALL_SLICE ((size_t)7U)
#define TEST_ARENA_CHUNK_A ((size_t)32U)
#define TEST_ARENA_CHUNK_B ((size_t)64U)
#define TEST_ARENA_EXTERNAL_BYTES ((size_t)128U)
#define TEST_ARENA_PATTERN ((uint8_t)0x7BU)

#endif
