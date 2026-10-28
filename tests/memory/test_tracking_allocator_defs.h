#ifndef TESTS_MEMORY_TEST_TRACKING_ALLOCATOR_DEFS_H
#define TESTS_MEMORY_TEST_TRACKING_ALLOCATOR_DEFS_H

#include <stddef.h>

#define TEST_TRACKING_SUITE_NAME "memory.tracking_allocator"
#define TEST_CASE_TRACK_PEAK_AND_REALLOC "tracks_active_bytes_peak_water_mark_and_reallocs"
#define TEST_CASE_TRACK_DOUBLE_FREE_AND_RESET "detects_invalid_free_and_supports_backing_arena_reset"

#define TEST_TRACK_SIZE_A ((size_t)32U)
#define TEST_TRACK_SIZE_B ((size_t)64U)
#define TEST_TRACK_SIZE_C ((size_t)128U)
#define TEST_TRACK_ARENA_BYTES ((size_t)1024U)

#endif
