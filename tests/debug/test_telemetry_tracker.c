#include "debug/test_telemetry_tracker.h"
#include <string.h>
#include "debug/telemetry_tracker.h"
#include "debug/test_telemetry_tracker_defs.h"
#include "framework/test_assertions.h"

static void test_telemetry_tracker_init_and_recording(TestCaseContext *ctx)
{
    TelemetryTracker tracker;
    TEST_CHECK_RESULT(ctx, telemetry_tracker_init(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TelemetryBudgetConfig budget = {
        .max_frame_ms = TEST_TELEMETRY_BUDGET_MS,
        .max_draw_calls = TEST_TELEMETRY_BUDGET_DRAWS,
        .max_arena_bytes = TEST_TELEMETRY_BUDGET_ARENA
    };
    TEST_CHECK_OK(ctx, telemetry_tracker_init(&tracker, &budget));
    TEST_CHECK_U32_EQ(ctx, tracker.sample_count, TELEMETRY_U32_ZERO);

    TEST_CHECK_OK(ctx, telemetry_tracker_begin_frame(&tracker, TEST_TELEMETRY_FRAME_1));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_phase(&tracker, TELEMETRY_PHASE_INPUT, TEST_TELEMETRY_PHASE_MS_INPUT));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_phase(&tracker, TELEMETRY_PHASE_PHYSICS, TEST_TELEMETRY_PHASE_MS_PHYSICS));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_phase(&tracker, TELEMETRY_PHASE_RENDER_GPU, TEST_TELEMETRY_PHASE_MS_RENDER));

    TEST_CHECK_OK(ctx, telemetry_tracker_record_memory(&tracker, TEST_TELEMETRY_MEM_PERM, TEST_TELEMETRY_MEM_SCENE, TEST_TELEMETRY_MEM_FRAME));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_render_stats(&tracker, TEST_TELEMETRY_DRAWS, TEST_TELEMETRY_CULLED, TEST_TELEMETRY_RENDERED));
    TEST_CHECK_OK(ctx, telemetry_tracker_record_sim_stats(&tracker, TEST_TELEMETRY_ENTITIES, TEST_TELEMETRY_CONTACTS, TEST_TELEMETRY_I18N_MISS));

    TEST_CHECK_OK(ctx, telemetry_tracker_end_frame(&tracker));
    TEST_CHECK_U32_EQ(ctx, tracker.sample_count, TELEMETRY_U32_ONE);

    FrameTelemetrySample latest;
    TEST_CHECK_OK(ctx, telemetry_tracker_get_latest(&tracker, &latest));
    TEST_CHECK_U64_EQ(ctx, latest.frame_index, TEST_TELEMETRY_FRAME_1);
    TEST_CHECK_FLOAT_NEAR(ctx, latest.phase_ms[TELEMETRY_PHASE_INPUT], TEST_TELEMETRY_PHASE_MS_INPUT, TELEMETRY_EPSILON);
    TEST_CHECK_U32_EQ(ctx, latest.draw_calls, TEST_TELEMETRY_DRAWS);
    TEST_CHECK_SIZE_EQ(ctx, latest.frame_arena_bytes, (size_t)TEST_TELEMETRY_MEM_FRAME);
}

static void test_telemetry_tracker_ring_buffer_and_stats(TestCaseContext *ctx)
{
    TelemetryTracker tracker;
    TEST_CHECK_OK(ctx, telemetry_tracker_init(&tracker, NULL));

    for (uint32_t i = TEST_TELEMETRY_U32_ZERO; i < TEST_TELEMETRY_FRAMES_OVERFLOW; ++i) {
        TEST_CHECK_OK(ctx, telemetry_tracker_begin_frame(&tracker, (uint64_t)i));
        TEST_CHECK_OK(ctx, telemetry_tracker_record_phase(&tracker, TELEMETRY_PHASE_GAMEPLAY, TEST_TELEMETRY_PHASE_MS_PHYSICS));
        TEST_CHECK_OK(ctx, telemetry_tracker_record_render_stats(&tracker, TEST_TELEMETRY_DRAWS, TEST_TELEMETRY_CULLED, TEST_TELEMETRY_RENDERED));
        TEST_CHECK_OK(ctx, telemetry_tracker_record_memory(&tracker, TEST_TELEMETRY_MEM_PERM, TEST_TELEMETRY_MEM_SCENE, TEST_TELEMETRY_MEM_FRAME));
        TEST_CHECK_OK(ctx, telemetry_tracker_end_frame(&tracker));
    }

    TEST_CHECK_U32_EQ(ctx, tracker.sample_count, TELEMETRY_RING_CAPACITY);
    TEST_CHECK_U64_EQ(ctx, tracker.total_frames, (uint64_t)TEST_TELEMETRY_FRAMES_OVERFLOW);

    TelemetryStats stats;
    TEST_CHECK_OK(ctx, telemetry_tracker_compute_stats(&tracker, &stats));
    TEST_CHECK_FLOAT_NEAR(ctx, stats.avg_frame_ms, TEST_TELEMETRY_PHASE_MS_PHYSICS, TELEMETRY_EPSILON);
    TEST_CHECK_U32_EQ(ctx, stats.avg_draw_calls, TEST_TELEMETRY_DRAWS);
    TEST_CHECK_FALSE(ctx, stats.frame_budget_exceeded);
}

static const TestCaseDesc TELEMETRY_CASES[] = {
    { TEST_TELEMETRY_CASE_REC, test_telemetry_tracker_init_and_recording },
    { TEST_TELEMETRY_CASE_STATS, test_telemetry_tracker_ring_buffer_and_stats }
};

void test_telemetry_tracker_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_TELEMETRY_SUITE,
        .cases = TELEMETRY_CASES,
        .case_count = sizeof(TELEMETRY_CASES) / sizeof(TELEMETRY_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
