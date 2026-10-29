#ifndef TESTS_FRAMEWORK_TEST_DEFS_H
#define TESTS_FRAMEWORK_TEST_DEFS_H

#define TEST_MAX_SUITES 256U
#define TEST_MAX_CASES_PER_SUITE 64U

#define TEST_FIRST_CLI_ARG_INDEX 1
#define TEST_CLI_PAIR_STEP 2

#define TEST_CLI_FLAG_SUITE "--suite"

#define TEST_FMT_SUITE_HEADER "[SUITE] %s (%zu cases)\n"
#define TEST_FMT_CASE_PASS "  [PASS] %s\n"
#define TEST_FMT_CASE_FAIL "  [FAIL] %s (%u failed assertions)\n"
#define TEST_FMT_CASE_LEAK "  [LEAK] %s (bytes=%zu blocks=%llu invalid_frees=%u align_err=%u)\n"
#define TEST_FMT_ASSERT_FAIL "    [ASSERT] %s:%d -> %s\n"
#define TEST_FMT_SUMMARY "[SUMMARY] suites=%zu cases=%zu passed=%zu failed=%zu assertions=%llu\n"
#define TEST_FMT_NO_MATCH "[ERROR] No test suites matched filter: %s\n"

#define TEST_FLOAT_EPSILON 0.00001F
#define TEST_DOUBLE_EPSILON 0.0000001

#endif
