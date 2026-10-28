#ifndef TESTS_CONTAINERS_TEST_SLOT_MAP_DEFS_H
#define TESTS_CONTAINERS_TEST_SLOT_MAP_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_SLOT_MAP_SUITE_NAME "containers.slot_map"
#define TEST_CASE_SM_INSERT_REMOVE_STALE_AND_REMAP "rejects_stale_handles_and_remaps_swapped_dense_payloads"
#define TEST_CASE_SM_CLEAR_GUARDS_AND_OOM "invalidates_all_handles_on_clear_and_passes_oom_sweep"

#define TEST_SM_TYPE_ENTITY ((uint16_t)11U)
#define TEST_SM_TYPE_OTHER ((uint16_t)22U)
#define TEST_SM_INIT_CAP ((size_t)2U)
#define TEST_SM_OOM_INSERT_COUNT ((size_t)12U)
#define TEST_SM_PAYLOAD_A ((uint64_t)1010ULL)
#define TEST_SM_PAYLOAD_B ((uint64_t)2020ULL)
#define TEST_SM_PAYLOAD_C ((uint64_t)3030ULL)
#define TEST_SM_PAYLOAD_D ((uint64_t)4040ULL)
#define TEST_SM_COUNT_THREE ((size_t)3U)

#endif
