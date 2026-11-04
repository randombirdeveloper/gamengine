#include "game/test_fps_reload_timeline.h"
#include <math.h>
#include <string.h>
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_reload_timeline.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_reload_timeline_defs.h"

static void test_timelines(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsReloadTimeline mag = {0};
    FpsReloadTimeline tube = {0};
    TEST_CHECK_OK(context, fps_reload_timeline_load(context->allocator, &fixture.vfs, &mag, &tube));
    TEST_CHECK_OK(context, fps_reload_timeline_validate(&mag, false));
    TEST_CHECK_OK(context, fps_reload_timeline_validate(&tube, true));
    TEST_CHECK_TRUE(context, mag.stages[FPS_RELOAD_STAGE_SEAT] > FLOAT_ZERO);
    TEST_CHECK_TRUE(context, tube.stages[FPS_RELOAD_STAGE_INSERT] > FLOAT_ZERO);
    TEST_CHECK_RESULT(context, fps_reload_timeline_validate(&mag, true), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_validate(NULL, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_load(NULL, &fixture.vfs, &mag, &tube), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_load(context->allocator, NULL, &mag, &tube), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_load(context->allocator, &fixture.vfs, NULL, &tube), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_load(context->allocator, &fixture.vfs, &mag, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_load(context->allocator, &fixture.vfs, &mag, &mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_marker_guards(TestCaseContext *context)
{
    FpsReloadTimeline mag = {0};
    SkeletalMarker markers[] = TEST_RELOAD_MARKERS;
    AssetSkeletalClip clip = {0};
    clip.markers = markers;
    clip.marker_count = (uint32_t)(sizeof(markers) / sizeof(markers[INDEX_FIRST]));
    clip.duration_seconds = TEST_RELOAD_DURATION;
    TEST_CHECK_OK(context, fps_reload_timeline_from_clip(&clip, false, &mag));
    FpsReloadTimeline original = mag;
    markers[U32_ONE] = markers[U32_ZERO];
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_TRUE(context, memcmp(&mag, &original, sizeof(mag)) == I32_ZERO);
    markers[U32_ZERO].time_seconds = NAN;
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(NULL, false, &mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    SkeletalMarker baseline[] = TEST_RELOAD_MARKERS;
    memcpy(markers, baseline, sizeof(markers));
    clip.marker_count -= U32_ONE;
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    clip.marker_count += U32_ONE;
    markers[U32_ONE].time_seconds = markers[U32_ZERO].time_seconds;
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    memcpy(markers, baseline, sizeof(markers));
    clip.duration_seconds = FLOAT_ZERO;
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    clip.markers = NULL;
    TEST_CHECK_RESULT(context, fps_reload_timeline_from_clip(&clip, false, &mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    mag.duration = NAN;
    TEST_CHECK_RESULT(context, fps_reload_timeline_validate(&mag, false), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    mag = original;
    mag.stages[FPS_RELOAD_STAGE_SEAT] = FLOAT_ZERO;
    TEST_CHECK_RESULT(context, fps_reload_timeline_validate(&mag, false), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
}
static EngineResult load_oom(Allocator *allocator, void *user_data)
{
    TestFpsGpuFixture *fixture = user_data;
    FpsReloadTimeline magazine = {0};
    FpsReloadTimeline tube = {0};
    return fps_reload_timeline_load(allocator, &fixture->vfs, &magazine, &tube);
}
static void test_oom(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    fixture_memory_run_oom_sweep(context, load_oom, &fixture, TEST_RELOAD_TIMELINE_OOM_LIMIT);
    test_fps_gpu_fixture_cleanup(&fixture);
}
void test_fps_reload_timeline_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_RELOAD_TIMELINE_LOAD, test_timelines}, {TEST_RELOAD_TIMELINE_GUARDS, test_marker_guards}, {TEST_RELOAD_TIMELINE_OOM, test_oom}};
    TestSuiteDesc suite = {TEST_RELOAD_TIMELINE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
