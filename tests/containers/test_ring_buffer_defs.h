#ifndef TESTS_CONTAINERS_TEST_RING_BUFFER_DEFS_H
#define TESTS_CONTAINERS_TEST_RING_BUFFER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_RING_BUFFER_SUITE_NAME "containers.ring_buffer"
#define TEST_CASE_RB_WRAP_OVERWRITE_AND_OFFSET "handles_fifo_wrap_around_overwrite_eviction_and_offsets"
#define TEST_CASE_RB_GUARDS_AND_OOM "rejects_invalid_configs_and_passes_oom_sweep"

#define TEST_RB_CAPACITY ((size_t)4U)
#define TEST_RB_OFFSET_LAST ((size_t)3U)
#define TEST_RB_VAL_10 ((uint32_t)10U)
#define TEST_RB_VAL_20 ((uint32_t)20U)
#define TEST_RB_VAL_30 ((uint32_t)30U)
#define TEST_RB_VAL_40 ((uint32_t)40U)
#define TEST_RB_VAL_50 ((uint32_t)50U)
#define TEST_RB_VAL_60 ((uint32_t)60U)

#endif
