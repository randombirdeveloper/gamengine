#ifndef TESTS_CONTAINERS_TEST_DENSE_ARRAY_DEFS_H
#define TESTS_CONTAINERS_TEST_DENSE_ARRAY_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_DENSE_ARRAY_SUITE_NAME "containers.dense_array"
#define TEST_CASE_DA_GROWTH_PUSH_POP_SWAP "grows_geometrically_and_handles_push_pop_and_swap_remove"
#define TEST_CASE_DA_BOUNDS_AND_OOM "enforces_bounds_guards_and_passes_oom_sweep"

#define TEST_DA_PUSH_TOTAL ((size_t)24U)
#define TEST_DA_INITIAL_SMALL_CAP ((size_t)2U)
#define TEST_DA_OOB_INDEX ((size_t)99U)
#define TEST_DA_BAD_ALIGN ((size_t)3U)
#define TEST_DA_VAL_MULTIPLIER ((uint32_t)10U)
#define TEST_DA_VAL_A ((uint32_t)100U)
#define TEST_DA_VAL_B ((uint32_t)200U)
#define TEST_DA_VAL_C ((uint32_t)300U)
#define TEST_DA_COUNT_THREE ((size_t)3U)

#endif
