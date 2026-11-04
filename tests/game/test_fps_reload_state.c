#include "game/test_fps_reload_state.h"
#include <string.h>
#include "fixtures/fixture_fps_game_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_reload_state.h"
#include "game/test_fps_reload_state_defs.h"
#include "math/math_defs.h"

static const FpsReloadTimeline k_magazine_timeline = FIXTURE_FPS_MAG_TIMELINE;
static const FpsReloadTimeline k_tube_timeline = FIXTURE_FPS_TUBE_TIMELINE;

static void test_cancel_before_remove(TestCaseContext *ctx)
{
    FpsReloadState state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));
    TEST_CHECK_TRUE(ctx, state.has_magazine);
    TEST_CHECK_FALSE(ctx, state.is_reloading);

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_HALF,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
    TEST_CHECK_TRUE(ctx, state.is_reloading);
    TEST_CHECK_U32_EQ(ctx, state.stage, FPS_RELOAD_STAGE_LOWER);

    TEST_CHECK_OK(ctx, fps_reload_state_cancel(&state));
    TEST_CHECK_FALSE(ctx, state.is_reloading);
    TEST_CHECK_TRUE(ctx, state.has_magazine);
    TEST_CHECK_U32_EQ(ctx, state.stage, FPS_RELOAD_STAGE_IDLE);
}

static void test_cancel_after_remove(TestCaseContext *ctx)
{
    FpsReloadState state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_HALF,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));

    uint32_t current_mag = TEST_RELOAD_MAG_HALF;
    uint32_t reserve = TEST_RELOAD_RESERVE_PLENTY;
    bool spawn_mag = false;

    float step_to_remove = state.timeline.stages[FPS_RELOAD_STAGE_LOWER] + state.timeline.stages[FPS_RELOAD_STAGE_RELEASE] + TEST_RELOAD_DT_STEP;
    TEST_CHECK_OK(ctx, fps_reload_state_step(&state, step_to_remove, &current_mag, &reserve,
        TEST_RELOAD_MAG_CAP, &audio, &spawn_mag));

    TEST_CHECK_FALSE(ctx, state.has_magazine);
    TEST_CHECK_TRUE(ctx, spawn_mag);
    TEST_CHECK_U32_EQ(ctx, current_mag, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, reserve, TEST_RELOAD_RESERVE_PLENTY + TEST_RELOAD_MAG_HALF);

    TEST_CHECK_OK(ctx, fps_reload_state_cancel(&state));
    TEST_CHECK_FALSE(ctx, state.is_reloading);
    TEST_CHECK_FALSE(ctx, state.has_magazine);
    TEST_CHECK_U32_EQ(ctx, state.stage, FPS_RELOAD_STAGE_IDLE);
}

static void test_shotgun_tube(TestCaseContext *ctx)
{
    FpsReloadState state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_SHOTGUN, &k_tube_timeline));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_SHOTGUN, TEST_RELOAD_SHOTGUN_CURRENT,
        TEST_RELOAD_SHOTGUN_CAP, TEST_RELOAD_RESERVE_LOW, &audio));

    uint32_t current_mag = TEST_RELOAD_SHOTGUN_CURRENT;
    uint32_t reserve = TEST_RELOAD_RESERVE_LOW;
    bool spawn_mag = false;

    float step_to_insert = state.timeline.stages[FPS_RELOAD_STAGE_LOWER] + state.timeline.stages[FPS_RELOAD_STAGE_INSERT];
    TEST_CHECK_OK(ctx, fps_reload_state_step(&state, step_to_insert, &current_mag, &reserve,
        TEST_RELOAD_SHOTGUN_CAP, &audio, &spawn_mag));

    TEST_CHECK_TRUE(ctx, current_mag > TEST_RELOAD_SHOTGUN_CURRENT);
    TEST_CHECK_FALSE(ctx, spawn_mag);

    TEST_CHECK_OK(ctx, fps_reload_state_cancel(&state));
    TEST_CHECK_FALSE(ctx, state.is_reloading);
    TEST_CHECK_TRUE(ctx, current_mag > TEST_RELOAD_SHOTGUN_CURRENT);
}

static void test_empty_vs_tactical(TestCaseContext *ctx)
{
    FpsReloadState tactical_state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&tactical_state, FPS_WEAPON_AK47, &k_magazine_timeline));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&tactical_state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_HALF,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
    TEST_CHECK_U32_EQ(ctx, tactical_state.reload_type, FPS_RELOAD_TYPE_MAG_TACTICAL);

    FpsReloadState empty_state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&empty_state, FPS_WEAPON_AK47, &k_magazine_timeline));
    TEST_CHECK_OK(ctx, fps_reload_state_start(&empty_state, FPS_WEAPON_AK47, U32_ZERO,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
    TEST_CHECK_U32_EQ(ctx, empty_state.reload_type, FPS_RELOAD_TYPE_MAG_EMPTY);
}

static void test_reserve_guards(TestCaseContext *ctx)
{
    FpsReloadState state = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_HALF,
        TEST_RELOAD_MAG_CAP, U32_ZERO, &audio));
    TEST_CHECK_FALSE(ctx, state.is_reloading);

    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_CAP,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
    TEST_CHECK_FALSE(ctx, state.is_reloading);

    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_KNIFE, U32_ZERO,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_KNIFE, &k_magazine_timeline));
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_KNIFE, U32_ZERO,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
    TEST_CHECK_FALSE(ctx, state.is_reloading);
}

static void test_invalid_guards(TestCaseContext *ctx)
{
    FpsReloadState state = {0};
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t mag = TEST_RELOAD_MAG_HALF;
    uint32_t reserve = TEST_RELOAD_RESERVE_PLENTY;
    bool spawn_mag = false;

    TEST_CHECK_RESULT(ctx, fps_reload_state_init(NULL, FPS_WEAPON_AK47, &k_magazine_timeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_init(&state, FPS_WEAPON_COUNT, &k_magazine_timeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(NULL, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_COUNT, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(NULL, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, &audio, &spawn_mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, NULL, &reserve, TEST_RELOAD_MAG_CAP, &audio, &spawn_mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, NULL, TEST_RELOAD_MAG_CAP, &audio, &spawn_mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, NULL, &spawn_mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, &audio, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_INVALID, &mag, &reserve, TEST_RELOAD_MAG_CAP, &audio, &spawn_mag), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, U32_ZERO, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_CAP + U32_ONE, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));
    state.has_magazine = false;
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_CORRUPT_STATE);
    state.has_magazine = true;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio));
    state.stage = FPS_RELOAD_STAGE_IDLE;
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, &audio, &spawn_mag), ENGINE_RESULT_ERR_CORRUPT_STATE);
}

void test_fps_reload_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_RELOAD_CASE_CANCEL_BEFORE_REMOVE, test_cancel_before_remove},
        {TEST_RELOAD_CASE_CANCEL_AFTER_REMOVE, test_cancel_after_remove},
        {TEST_RELOAD_CASE_SHOTGUN_TUBE, test_shotgun_tube},
        {TEST_RELOAD_CASE_EMPTY_VS_TACTICAL, test_empty_vs_tactical},
        {TEST_RELOAD_CASE_RESERVE_GUARDS, test_reserve_guards},
        {TEST_RELOAD_CASE_INVALID_GUARDS, test_invalid_guards}
    };
    TestSuiteDesc suite = {TEST_RELOAD_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
