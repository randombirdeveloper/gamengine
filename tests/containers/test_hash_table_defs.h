#ifndef TESTS_CONTAINERS_TEST_HASH_TABLE_DEFS_H
#define TESTS_CONTAINERS_TEST_HASH_TABLE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_HASH_TABLE_SUITE_NAME "containers.hash_table"
#define TEST_CASE_HT_INSERT_REHASH_AND_OVERWRITE "handles_robin_hood_rehash_collisions_and_value_overwrite"
#define TEST_CASE_HT_REMOVE_BACKSHIFT_AND_OOM "preserves_probe_chains_on_remove_and_passes_oom_sweep"

#define TEST_HT_BULK_COUNT ((size_t)96U)
#define TEST_HT_OOM_COUNT ((size_t)40U)
#define TEST_HT_KEY_STRIDE ((uint64_t)1315423911ULL)
#define TEST_HT_VAL_OFFSET ((uint64_t)5000ULL)
#define TEST_HT_OVERWRITE_VAL ((uint64_t)999999ULL)
#define TEST_HT_MISSING_KEY ((uint64_t)0xDEADBEEFCAFE0001ULL)
#define TEST_HT_EVEN_DIVISOR ((size_t)2U)

#endif
