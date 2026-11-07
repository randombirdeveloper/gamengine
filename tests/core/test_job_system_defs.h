#ifndef TESTS_CORE_TEST_JOB_SYSTEM_DEFS_H
#define TESTS_CORE_TEST_JOB_SYSTEM_DEFS_H

#include "core/core_defs.h"

#define TEST_JOB_SYSTEM_SUITE_NAME "core.job_system"
#define TEST_CASE_JOB_SUBMIT_AND_DISPATCH "submit_and_dispatch"
#define TEST_CASE_JOB_GUARDS_CAPACITY_AND_OOM "guards_capacity_and_oom"

#define TEST_JOB_WORKER_COUNT ((uint32_t)2U)
#define TEST_JOB_QUEUE_CAPACITY ((size_t)8U)
#define TEST_JOB_SMALL_CAPACITY ((size_t)2U)
#define TEST_JOB_DISPATCH_TOTAL ((uint32_t)10U)
#define TEST_JOB_DISPATCH_GROUP_SIZE ((uint32_t)4U)
#define TEST_JOB_EXPECTED_GROUPS ((uint32_t)3U)
#define TEST_JOB_EXPECTED_SUM ((uint32_t)45U)
#define TEST_JOB_SINGLE_DELTA ((uint32_t)7U)
#define TEST_JOB_INVALID_WORKER ((uint32_t)99U)

#endif
