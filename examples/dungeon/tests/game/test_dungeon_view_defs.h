#ifndef TESTS_GAME_TEST_DUNGEON_VIEW_DEFS_H
#define TESTS_GAME_TEST_DUNGEON_VIEW_DEFS_H

#include <stdint.h>

#define TEST_VIEW_SUITE_NAME "test_dungeon_view"
#define TEST_VIEW_CASE_NOMINAL "nominal_lifecycle_and_render"
#define TEST_VIEW_CASE_BOUNDS "bounds_and_null_guards"
#define TEST_VIEW_CASE_OOM "oom_allocation_sweep"

#define TEST_VIEW_WIDTH ((uint32_t)320U)
#define TEST_VIEW_HEIGHT ((uint32_t)180U)
#define TEST_VIEW_SEED ((uint64_t)12345ULL)
#define TEST_VIEW_DELTA ((float)0.016f)
#define TEST_VIEW_OOM_MAX_CALLS ((uint64_t)64ULL)

#endif
