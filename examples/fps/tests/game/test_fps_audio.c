#include "game/test_fps_audio.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_audio.h"
#include "game/test_fps_audio_defs.h"
#include "math/math_defs.h"

static void test_fps_audio_assets_case(TestCaseContext *ctx)
{
    const char *path = NULL;
    TEST_CHECK_OK(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_RIFLE_SHOT, &path));
    TEST_CHECK_NOT_NULL(ctx, path);

    TEST_CHECK_OK(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_KNIFE_SLASH, &path));
    TEST_CHECK_NOT_NULL(ctx, path);

    TEST_CHECK_OK(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_STEP_SNEAK, &path));
    TEST_CHECK_NOT_NULL(ctx, path);

    TEST_CHECK_OK(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_SNIPER_SHOT, &path));
    TEST_CHECK_NOT_NULL(ctx, path);

    TEST_CHECK_OK(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_SCOPE_IN, &path));
    TEST_CHECK_NOT_NULL(ctx, path);
}

static void test_fps_audio_volumes_case(TestCaseContext *ctx)
{
    float vol = 0.0f;
    TEST_CHECK_OK(ctx, fps_audio_get_event_volume(FPS_AUDIO_EVENT_RIFLE_SHOT, &vol));
    TEST_CHECK_FLOAT_NEAR(ctx, vol, 1.0f, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_audio_get_event_volume(FPS_AUDIO_EVENT_SNIPER_SHOT, &vol));
    TEST_CHECK_FLOAT_NEAR(ctx, vol, 1.0f, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_audio_get_event_volume(FPS_AUDIO_EVENT_STEP_SNEAK, &vol));
    TEST_CHECK_TRUE(ctx, vol < 0.3f);
}

static void test_fps_audio_spatial_case(TestCaseContext *ctx)
{
    bool is_sp = false;
    TEST_CHECK_OK(ctx, fps_audio_is_spatial_event(FPS_AUDIO_EVENT_MONSTER_GROWL, &is_sp));
    TEST_CHECK_TRUE(ctx, is_sp);

    TEST_CHECK_OK(ctx, fps_audio_is_spatial_event(FPS_AUDIO_EVENT_EQUIP, &is_sp));
    TEST_CHECK_FALSE(ctx, is_sp);
}

static void test_fps_audio_invalid_case(TestCaseContext *ctx)
{
    const char *path = NULL;
    float vol = 0.0f;
    bool is_sp = false;
    TEST_CHECK_RESULT(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_NONE, &path), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_audio_get_event_asset_path(FPS_AUDIO_EVENT_COUNT, &path), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_audio_get_event_volume(FPS_AUDIO_EVENT_NONE, &vol), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_audio_is_spatial_event(FPS_AUDIO_EVENT_NONE, &is_sp), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_fps_audio_cases[] = {
    {TEST_CASE_FPS_AUDIO_ASSETS, test_fps_audio_assets_case},
    {TEST_CASE_FPS_AUDIO_VOLUMES, test_fps_audio_volumes_case},
    {TEST_CASE_FPS_AUDIO_SPATIAL, test_fps_audio_spatial_case},
    {TEST_CASE_FPS_AUDIO_INVALID, test_fps_audio_invalid_case}
};

static const TestSuiteDesc k_fps_audio_suite = {
    TEST_FPS_AUDIO_SUITE_NAME,
    k_fps_audio_cases,
    sizeof(k_fps_audio_cases) / sizeof(k_fps_audio_cases[0])
};

void test_fps_audio_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_audio_suite);
}
