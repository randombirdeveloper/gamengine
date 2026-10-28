#ifndef TESTS_LOG_TEST_LOG_SINK_MEMORY_DEFS_H
#define TESTS_LOG_TEST_LOG_SINK_MEMORY_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_LOG_MEM_SUITE_NAME "log_sink_memory"
#define TEST_CASE_LOG_MEM_RING_OVERWRITE_AND_CLEAR "ring_overwrite_order_and_clear"
#define TEST_CASE_LOG_MEM_GUARDS_AND_OOM "invalid_arguments_and_oom"

#define TEST_LOG_MEM_SMALL_CAP ((size_t)2U)
#define TEST_LOG_MEM_CODE_1 "diag.step.one"
#define TEST_LOG_MEM_CODE_2 "diag.step.two"
#define TEST_LOG_MEM_CODE_3 "diag.step.three"
#define TEST_LOG_MEM_EXP_SEQ_OLDEST ((uint64_t)2ULL)
#define TEST_LOG_MEM_EXP_SEQ_NEWEST ((uint64_t)3ULL)

#endif
