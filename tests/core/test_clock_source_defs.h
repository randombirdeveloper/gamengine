#ifndef TESTS_CORE_TEST_CLOCK_SOURCE_DEFS_H
#define TESTS_CORE_TEST_CLOCK_SOURCE_DEFS_H

#include <stdint.h>

#define TEST_CLOCK_SOURCE_SUITE_NAME "core.clock_source"
#define TEST_CASE_CLOCK_SOURCE_NOMINAL "clock_source_ticks_frequency_and_elapsed"
#define TEST_CASE_CLOCK_SOURCE_GUARDS "clock_source_null_guards_and_zero_freq"

#define TEST_CLOCK_FREQ_1GHZ ((uint64_t)1000000000ULL)
#define TEST_CLOCK_START_TICKS ((uint64_t)1000000ULL)
#define TEST_CLOCK_ADVANCE_HALF_SEC ((uint64_t)500000000ULL)
#define TEST_CLOCK_TOLERANCE (0.000001)
#define TEST_CLOCK_EXPECTED_HALF_SEC (0.5)

#endif
