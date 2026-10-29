#include "debug/test_profiler_overlay.h"
#include <string.h>
#include "debug/profiler_overlay.h"
#include "debug/test_profiler_overlay_defs.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"

static void test_profiler_overlay_lifecycle_and_visibility(TestCaseContext *ctx)
{
    TelemetryTracker tracker;
    TEST_CHECK_OK(ctx, telemetry_tracker_init(&tracker, NULL));

    ProfilerOverlay overlay;
    TEST_CHECK_RESULT(ctx, profiler_overlay_init(NULL, ctx->allocator, &tracker, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, profiler_overlay_init(&overlay, NULL, &tracker, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, profiler_overlay_init(&overlay, ctx->allocator, &tracker, NULL, NULL));
    TEST_CHECK_TRUE(ctx, profiler_overlay_is_visible(&overlay));

    profiler_overlay_toggle(&overlay);
    TEST_CHECK_FALSE(ctx, profiler_overlay_is_visible(&overlay));

    profiler_overlay_set_visible(&overlay, true);
    TEST_CHECK_TRUE(ctx, profiler_overlay_is_visible(&overlay));

    const UiWidgetTree *tree = NULL;
    TEST_CHECK_OK(ctx, profiler_overlay_get_widget_tree(&overlay, &tree));
    TEST_CHECK_NOT_NULL(ctx, tree);

    TEST_CHECK_OK(ctx, profiler_overlay_cleanup(&overlay));
}

static void test_profiler_overlay_update_and_formatting(TestCaseContext *ctx)
{
    FixtureDataTriad triad;
    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));

    TelemetryTracker tracker;
    TEST_CHECK_OK(ctx, telemetry_tracker_init(&tracker, NULL));

    TEST_CHECK_OK(ctx, telemetry_tracker_begin_frame(&tracker, TEST_PROFILER_FRAME_1));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_phase(&tracker, TELEMETRY_PHASE_INPUT, TEST_PROFILER_FRAME_MS));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_render_stats(&tracker, TEST_PROFILER_DRAWS, TELEMETRY_U32_ZERO, TEST_PROFILER_DRAWS));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_memory(&tracker, TELEMETRY_U32_ZERO, TELEMETRY_U32_ZERO, (size_t)TEST_PROFILER_ARENA));
    TEST_CHECK_OK(ctx, telemetry_tracker_end_frame(&tracker));

    ProfilerOverlay overlay;
    TEST_CHECK_OK(ctx, profiler_overlay_init(&overlay, ctx->allocator, &tracker, triad.i18n, NULL));

    TEST_CHECK_OK(ctx, profiler_overlay_update(&overlay, TEST_PROFILER_CANVAS_W, TEST_PROFILER_CANVAS_H));

    TEST_CHECK_OK(ctx, profiler_overlay_cleanup(&overlay));
    fixture_data_triad_destroy(&triad);
}

static const TestCaseDesc PROFILER_CASES[] = {
    { TEST_PROFILER_CASE_LIFECYCLE, test_profiler_overlay_lifecycle_and_visibility },
    { TEST_PROFILER_CASE_UPDATE, test_profiler_overlay_update_and_formatting }
};

void test_profiler_overlay_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_PROFILER_SUITE,
        .cases = PROFILER_CASES,
        .case_count = sizeof(PROFILER_CASES) / sizeof(PROFILER_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
