#include "core/test_engine_app_pacer.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_app_pacer.h"
#include "core/test_engine_app_pacer_defs.h"
#include "framework/test_assertions.h"

typedef struct MockClockData {
    uint64_t ticks;
    uint64_t freq;
} MockClockData;

static uint64_t mock_clock_ticks(void *user_data)
{
    MockClockData *d = (MockClockData *)user_data;
    return (d != NULL) ? d->ticks : TEST_PACER_MOCK_FREQ;
}

static uint64_t mock_clock_frequency(void *user_data)
{
    MockClockData *d = (MockClockData *)user_data;
    return (d != NULL) ? d->freq : TEST_PACER_MOCK_FREQ;
}

static void test_pacer_lifecycle_and_tick(TestCaseContext *ctx)
{
    MockClockData d = {TEST_PACER_FRAME_TICKS, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));

    EngineAppPacerConfig cfg = {0};
    cfg.is_headless = false;
    cfg.frame_limit_hz = TEST_PACER_TARGET_FPS;
    cfg.vsync_enabled = false;
    cfg.presentation_handles_pacing = false;

    EngineAppPacer pacer = {0};
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, &clock, &cfg));
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));

    d.ticks += TEST_PACER_FRAME_TICKS;
    double delta = engine_app_pacer_begin_frame(&pacer);
    TEST_CHECK_TRUE(ctx, delta > 0.0);
    engine_app_pacer_end_frame(&pacer, NULL);
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));
}

static void test_pacer_headless_limit(TestCaseContext *ctx)
{
    MockClockData d = {0, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));

    EngineAppPacerConfig cfg = {0};
    cfg.is_headless = true;
    cfg.headless_frame_limit = TEST_PACER_HEADLESS_LIMIT;

    EngineAppPacer pacer = {0};
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, &clock, &cfg));
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));

    for (size_t i = 0; i < TEST_PACER_HEADLESS_LIMIT; ++i) {
        TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));
        engine_result_ignore(engine_app_pacer_begin_frame(&pacer));
        engine_app_pacer_end_frame(&pacer, NULL);
    }
    TEST_CHECK_FALSE(ctx, engine_app_pacer_is_running(&pacer));
}

static void test_pacer_invalid_args(TestCaseContext *ctx)
{
    MockClockData d = {0, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));
    EngineAppPacerConfig cfg = {0};

    TEST_CHECK_RESULT(ctx, engine_app_pacer_init(NULL, &clock, &cfg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_app_pacer_init((EngineAppPacer *)1, NULL, &cfg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_app_pacer_init((EngineAppPacer *)1, &clock, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, engine_app_pacer_begin_frame(NULL) == 0.0);
    engine_app_pacer_end_frame(NULL, NULL);
    TEST_CHECK_FALSE(ctx, engine_app_pacer_is_running(NULL));
}

static void test_pacer_vsync_no_sleep(TestCaseContext *ctx)
{
    MockClockData d = {0, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));

    EngineAppPacerConfig cfg = {0};
    cfg.vsync_enabled = true;
    cfg.presentation_handles_pacing = true;
    cfg.frame_limit_hz = TEST_PACER_TARGET_FPS;

    EngineAppPacer pacer = {0};
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, &clock, &cfg));
    engine_result_ignore(engine_app_pacer_begin_frame(&pacer));
    engine_app_pacer_end_frame(&pacer, NULL);
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));
}

static void test_pacer_frame_limiter_drift(TestCaseContext *ctx)
{
    MockClockData d = {TEST_PACER_FRAME_TICKS, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));

    EngineAppPacerConfig cfg = {0};
    cfg.frame_limit_hz = TEST_PACER_TARGET_FPS;

    EngineAppPacer pacer = {0};
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, &clock, &cfg));
    uint64_t start_target = pacer.next_frame_target_ticks;

    for (size_t i = 0; i < 60; ++i) {
        d.ticks += TEST_PACER_FRAME_TICKS;
        engine_result_ignore(engine_app_pacer_begin_frame(&pacer));
        engine_app_pacer_end_frame(&pacer, NULL);
    }
    uint64_t expected_target = start_target + (TEST_PACER_FRAME_TICKS * 60ULL);
    TEST_CHECK_U64_EQ(ctx, pacer.next_frame_target_ticks, expected_target);
}

static void test_pacer_reset_reference(TestCaseContext *ctx)
{
    MockClockData d = {1000, TEST_PACER_MOCK_FREQ};
    ClockSourceVTable vt = {mock_clock_ticks, mock_clock_frequency};
    ClockSource clock = {0};
    TEST_CHECK_OK(ctx, clock_source_init(&clock, &vt, &d));

    EngineAppPacerConfig cfg = {0};
    cfg.frame_limit_hz = TEST_PACER_TARGET_FPS;

    EngineAppPacer pacer = {0};
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, &clock, &cfg));
    d.ticks = 5000000ULL;
    engine_app_pacer_reset_reference(&pacer);
    TEST_CHECK_U64_EQ(ctx, pacer.curr_ticks, 5000000ULL);
    TEST_CHECK_U64_EQ(ctx, pacer.prev_ticks, 5000000ULL);
    TEST_CHECK_U64_EQ(ctx, pacer.next_frame_target_ticks, 5000000ULL);
}

static const TestCaseDesc PACER_TEST_CASES[] = {
    { TEST_CASE_PACER_LIFECYCLE, test_pacer_lifecycle_and_tick },
    { TEST_CASE_PACER_HEADLESS, test_pacer_headless_limit },
    { TEST_CASE_PACER_INVALID, test_pacer_invalid_args },
    { TEST_CASE_PACER_VSYNC, test_pacer_vsync_no_sleep },
    { TEST_CASE_PACER_DRIFT, test_pacer_frame_limiter_drift },
    { TEST_CASE_PACER_RESET, test_pacer_reset_reference }
};

void test_engine_app_pacer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PACER_SUITE_NAME;
    suite.cases = PACER_TEST_CASES;
    suite.case_count = sizeof(PACER_TEST_CASES) / sizeof(PACER_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
