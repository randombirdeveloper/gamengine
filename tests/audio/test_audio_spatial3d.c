#include "audio/test_audio_spatial3d.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "audio/audio_spatial3d.h"
#include "audio/test_audio_spatial3d_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_distance_attenuation_models(TestCaseContext *ctx)
{
    AudioSpatialListener listener = audio_spatial_listener_default();
    AudioSpatialEmitter emitter = audio_spatial_emitter_default();
    float att = 0.0f;
    float pan = 0.0f;

    emitter.min_distance = TEST_AUDIO_SPATIAL_DIST_MIN;
    emitter.max_distance = TEST_AUDIO_SPATIAL_DIST_MAX;

    emitter.pos_z = TEST_AUDIO_SPATIAL_DIST_MIN * TEST_AUDIO_SPATIAL_FACTOR_HALF;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, att == AUDIO_VOLUME_MAX);

    emitter.pos_z = TEST_AUDIO_SPATIAL_DIST_MAX * TEST_AUDIO_SPATIAL_FACTOR_BEYOND;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, att == AUDIO_VOLUME_MIN);

    emitter.pos_z = (TEST_AUDIO_SPATIAL_DIST_MIN + TEST_AUDIO_SPATIAL_DIST_MAX) * TEST_AUDIO_SPATIAL_FACTOR_HALF;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, att > AUDIO_VOLUME_MIN && att < AUDIO_VOLUME_MAX);
}

static void test_stereo_pan_left_center_right(TestCaseContext *ctx)
{
    AudioSpatialListener listener = audio_spatial_listener_default();
    AudioSpatialEmitter emitter = audio_spatial_emitter_default();
    float att = FLOAT_ZERO;
    float pan = FLOAT_ZERO;

    emitter.pos_z = TEST_AUDIO_SPATIAL_POS_Z;
    emitter.pos_x = FLOAT_ZERO;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, pan >= -TEST_AUDIO_SPATIAL_TOLERANCE && pan <= TEST_AUDIO_SPATIAL_TOLERANCE);

    emitter.pos_x = TEST_AUDIO_SPATIAL_OFFSET_RIGHT;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, pan > FLOAT_ZERO);

    emitter.pos_x = TEST_AUDIO_SPATIAL_OFFSET_LEFT;
    audio_spatial_calculate(&listener, &emitter, &att, &pan);
    TEST_CHECK_TRUE(ctx, pan < FLOAT_ZERO);
}

static const TestCaseDesc k_audio_spatial_cases[] = {
    {TEST_CASE_AUDIO_SPATIAL_DISTANCE, test_distance_attenuation_models},
    {TEST_CASE_AUDIO_SPATIAL_PAN, test_stereo_pan_left_center_right}};

void test_audio_spatial3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_AUDIO_SPATIAL_SUITE_NAME;
    suite.cases = k_audio_spatial_cases;
    suite.case_count = sizeof(k_audio_spatial_cases) / sizeof(k_audio_spatial_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
