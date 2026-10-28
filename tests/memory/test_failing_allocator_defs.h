#ifndef TESTS_MEMORY_TEST_FAILING_ALLOCATOR_DEFS_H
#define TESTS_MEMORY_TEST_FAILING_ALLOCATOR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_FAILING_SUITE_NAME "memory.failing_allocator"
#define TEST_CASE_FAIL_SINGLE_SHOT "injects_single_oom_on_exact_nth_call_and_recovers"
#define TEST_CASE_FAIL_SUBSEQUENT_AND_GUARDS "injects_persistent_oom_on_subsequent_calls_and_realloc"

#define TEST_FAIL_SECOND_CALL ((uint64_t)2ULL)
#define TEST_FAIL_EXPECTED_TWO_FAILURES ((uint64_t)2ULL)
#define TEST_FAIL_BLOCK_BYTES ((size_t)32U)
#define TEST_FAIL_GROWN_BYTES ((size_t)64U)

#endif
