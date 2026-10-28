#include "core/test_clock_source.h"
#include <string.h>
#include "core/clock_defs.h"
#include "core/clock_source.h"
#include "core/core_defs.h"
#include "core/test_clock_source_defs.h"
#include "framework/test_assertions.h"

typedef struct MockClockData {
    uint64_t current_ticks;
    uint64_t frequency;
} MockClockData;

static uint64_t mock_now_ticks(void *user_data)
{
    MockClockData *data = (MockClockData *)user_data;
    return (data != NULL) ? data->current_ticks : CLOCK_TICKS_ZERO;
}

static uint64_t mock_frequency(void *user_data)
{
    MockClockData *data = (MockClockData *)user_data;
    return (data != NULL) ? data->frequency : CLOCK_FREQ_ZERO;
}

static void test_ticks_frequency_and_elapsed(TestCaseContext *ctx)
{
    MockClockData data = {TEST_CLOCK_START_TICKS, TEST_CLOCK_FREQ_1GHZ};
    ClockSourceVTable vtable = {mock_now_ticks, mock_frequency};
    ClockSource clock = {0};
    uint64_t start = CLOCK_TICKS_ZERO;
    uint64_t end = CLOCK_TICKS_ZERO;
    double elapsed = CLOCK_SECONDS_ZERO;

    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vtable, &data));
    TEST_CHECK_U64_EQ(ctx, clock_source_frequency(&clock), TEST_CLOCK_FREQ_1GHZ);

    start = clock_source_now_ticks(&clock);
    TEST_CHECK_U64_EQ(ctx, start, TEST_CLOCK_START_TICKS);

    data.current_ticks += TEST_CLOCK_ADVANCE_HALF_SEC;
    end = clock_source_now_ticks(&clock);
    elapsed = clock_source_elapsed_seconds(&clock, start, end);
    TEST_CHECK_TRUE(ctx, elapsed >= (TEST_CLOCK_EXPECTED_HALF_SEC - TEST_CLOCK_TOLERANCE) &&
                         elapsed <= (TEST_CLOCK_EXPECTED_HALF_SEC + TEST_CLOCK_TOLERANCE));

    TEST_CHECK_TRUE(ctx, clock_source_elapsed_seconds(&clock, end, start) == CLOCK_SECONDS_ZERO);
}

static void test_null_guards_and_zero_freq(TestCaseContext *ctx)
{
    MockClockData zero_freq_data = {TEST_CLOCK_START_TICKS, CLOCK_FREQ_ZERO};
    ClockSourceVTable zero_vtable = {mock_now_ticks, mock_frequency};
    ClockSource clock = {0};

    TEST_CHECK_RESULT(ctx, clock_source_init(NULL, &zero_vtable, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clock_source_init(&clock, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, clock_source_init(&clock, &zero_vtable, &zero_freq_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_U64_EQ(ctx, clock_source_now_ticks(NULL), CLOCK_TICKS_ZERO);
    TEST_CHECK_U64_EQ(ctx, clock_source_frequency(NULL), CLOCK_FREQ_ZERO);
    TEST_CHECK_TRUE(ctx, clock_source_ticks_to_seconds(NULL, TEST_CLOCK_START_TICKS) == CLOCK_SECONDS_ZERO);
}

static const TestCaseDesc k_clock_source_cases[] = {
    {TEST_CASE_CLOCK_SOURCE_NOMINAL, test_ticks_frequency_and_elapsed},
    {TEST_CASE_CLOCK_SOURCE_GUARDS, test_null_guards_and_zero_freq}};

void test_clock_source_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CLOCK_SOURCE_SUITE_NAME;
    suite.cases = k_clock_source_cases;
    suite.case_count = sizeof(k_clock_source_cases) / sizeof(k_clock_source_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
