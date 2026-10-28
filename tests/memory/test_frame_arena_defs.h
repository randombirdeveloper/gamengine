#ifndef TESTS_MEMORY_TEST_FRAME_ARENA_DEFS_H
#define TESTS_MEMORY_TEST_FRAME_ARENA_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_FRAME_ARENA_SUITE_NAME "memory.frame_arena"
#define TEST_CASE_FRAME_CYCLE_AND_WATERMARK "resets_o1_per_frame_and_preserves_high_water_mark"
#define TEST_CASE_FRAME_OOM_AND_GUARDS "rejects_null_inputs_and_passes_oom_sweep"

#define TEST_FRAME_CAP_BYTES ((size_t)1024U)
#define TEST_FRAME_ALLOC_HEAVY ((size_t)320U)
#define TEST_FRAME_ALLOC_LIGHT ((size_t)64U)
#define TEST_FRAME_EXPECTED_INDEX_TWO ((uint64_t)2ULL)

#endif
