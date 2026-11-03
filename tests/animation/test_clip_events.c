#include "animation/test_clip_events.h"
#include <math.h>
#include <string.h>
#include "animation/clip_events.h"
#include "animation/test_clip_events_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_clip_events_linear(TestCaseContext *ctx)
{
    SkeletalMarker markers[TEST_CLIP_EVENTS_MARKER_COUNT] = {0};
    markers[INDEX_FIRST].event_id = 10U;
    markers[INDEX_FIRST].time_seconds = 0.2f;
    markers[U32_ONE].event_id = 20U;
    markers[U32_ONE].time_seconds = 0.5f;
    markers[U32_TWO].event_id = 30U;
    markers[U32_TWO].time_seconds = 0.8f;

    AssetSkeletalClip clip = {
        .duration_seconds = 1.0f,
        .marker_count = TEST_CLIP_EVENTS_MARKER_COUNT,
        .markers = markers
    };

    ClipEventBuffer buf = {0};
    TEST_CHECK_OK(ctx, clip_events_collect(&clip, 0.3f, 0.6f, false, &buf));
    TEST_CHECK_U32_EQ(ctx, buf.count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, buf.markers[INDEX_FIRST].event_id, 20U);

    TEST_CHECK_OK(ctx, clip_events_collect(&clip, 0.0f, 0.2f, false, &buf));
    TEST_CHECK_U32_EQ(ctx, buf.count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, buf.markers[INDEX_FIRST].event_id, 10U);
}

static void test_clip_events_loop(TestCaseContext *ctx)
{
    SkeletalMarker markers[TEST_CLIP_EVENTS_MARKER_COUNT] = {0};
    markers[INDEX_FIRST].event_id = 100U;
    markers[INDEX_FIRST].time_seconds = 0.2f;
    markers[U32_ONE].event_id = 200U;
    markers[U32_ONE].time_seconds = 0.5f;
    markers[U32_TWO].event_id = 300U;
    markers[U32_TWO].time_seconds = 0.8f;

    AssetSkeletalClip clip = {
        .duration_seconds = 1.0f,
        .marker_count = TEST_CLIP_EVENTS_MARKER_COUNT,
        .markers = markers
    };

    ClipEventBuffer buf = {0};
    TEST_CHECK_OK(ctx, clip_events_collect(&clip, 0.7f, 0.3f, true, &buf));
    TEST_CHECK_U32_EQ(ctx, buf.count, U32_TWO);
    TEST_CHECK_U32_EQ(ctx, buf.markers[INDEX_FIRST].event_id, 100U);
    TEST_CHECK_U32_EQ(ctx, buf.markers[U32_ONE].event_id, 300U);

    TEST_CHECK_RESULT(ctx, clip_events_collect(NULL, 0.0f, 0.5f, false, &buf), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_events_collect(&clip, 0.0f, 0.5f, false, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_events_collect(&clip, NAN, 0.5f, false, &buf), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CLIP_EVENTS_CASES[] = {
    { TEST_CLIP_EVENTS_CASE_LINEAR, test_clip_events_linear },
    { TEST_CLIP_EVENTS_CASE_LOOP, test_clip_events_loop }
};

void test_clip_events_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CLIP_EVENTS_SUITE;
    suite.cases = CLIP_EVENTS_CASES;
    suite.case_count = sizeof(CLIP_EVENTS_CASES) / sizeof(CLIP_EVENTS_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
