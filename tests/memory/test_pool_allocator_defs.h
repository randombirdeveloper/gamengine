#ifndef TESTS_MEMORY_TEST_POOL_ALLOCATOR_DEFS_H
#define TESTS_MEMORY_TEST_POOL_ALLOCATOR_DEFS_H

#include <stddef.h>

#define TEST_POOL_SUITE_NAME "memory.pool_allocator"
#define TEST_CASE_POOL_EXHAUSTION_AND_REUSE "enforces_64b_alignment_exhaustion_reuse_and_double_free_guard"
#define TEST_CASE_POOL_OOM_AND_INVALID_ARGS "rolls_back_partial_init_on_oom_and_rejects_invalid_args"

#define TEST_POOL_PAYLOAD_BYTES ((size_t)48U)
#define TEST_POOL_OVERSIZED_BYTES ((size_t)128U)
#define TEST_POOL_SLOT_CAP ((size_t)4U)

#endif
