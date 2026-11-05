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
    FpsReloadEventBatch batch = {0};

    float step_to_remove = state.timeline.stages[FPS_RELOAD_STAGE_LOWER] + state.timeline.stages[FPS_RELOAD_STAGE_RELEASE] + TEST_RELOAD_DT_STEP;
    TEST_CHECK_OK(ctx, fps_reload_state_step(&state, step_to_remove, &current_mag, &reserve,
        TEST_RELOAD_MAG_CAP, &batch));

    TEST_CHECK_FALSE(ctx, state.has_magazine);
    TEST_CHECK_TRUE(ctx, batch.count > U32_ZERO);
    bool found_drop = false;
    for (uint32_t i = U32_ZERO; i < batch.count; i += U32_ONE) {
        if (batch.events[i].spawn_dropped_mag) { found_drop = true; }
    }
    TEST_CHECK_TRUE(ctx, found_drop);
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
    FpsReloadEventBatch batch = {0};

    float step_to_insert = state.timeline.stages[FPS_RELOAD_STAGE_LOWER] + state.timeline.stages[FPS_RELOAD_STAGE_INSERT];
    TEST_CHECK_OK(ctx, fps_reload_state_step(&state, step_to_insert, &current_mag, &reserve,
        TEST_RELOAD_SHOTGUN_CAP, &batch));

    TEST_CHECK_TRUE(ctx, current_mag > TEST_RELOAD_SHOTGUN_CURRENT);
    TEST_CHECK_TRUE(ctx, batch.count > U32_ZERO);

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
    FpsReloadEventBatch batch = {0};

    TEST_CHECK_RESULT(ctx, fps_reload_state_init(NULL, FPS_WEAPON_AK47, &k_magazine_timeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_init(&state, FPS_WEAPON_COUNT, &k_magazine_timeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(NULL, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_COUNT, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(NULL, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, NULL, &reserve, TEST_RELOAD_MAG_CAP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, NULL, TEST_RELOAD_MAG_CAP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_INVALID, &mag, &reserve, TEST_RELOAD_MAG_CAP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, U32_ZERO, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, TEST_RELOAD_MAG_CAP + U32_ONE, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));
    state.has_magazine = false;
    TEST_CHECK_RESULT(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio), ENGINE_RESULT_ERR_CORRUPT_STATE);
    state.has_magazine = true;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, mag, TEST_RELOAD_MAG_CAP, reserve, &audio));
    state.stage = FPS_RELOAD_STAGE_IDLE;
    TEST_CHECK_RESULT(ctx, fps_reload_state_step(&state, TEST_RELOAD_DT_STEP, &mag, &reserve, TEST_RELOAD_MAG_CAP, &batch), ENGINE_RESULT_ERR_CORRUPT_STATE);
}

static void test_big_dt_vs_substep(TestCaseContext *ctx)
{
    FpsReloadState state_a = {0};
    FpsReloadState state_b = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state_a, FPS_WEAPON_AK47, &k_magazine_timeline));
    TEST_CHECK_OK(ctx, fps_reload_state_init(&state_b, FPS_WEAPON_AK47, &k_magazine_timeline));

    uint32_t audio_a = FPS_AUDIO_EVENT_NONE;
    uint32_t audio_b = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state_a, FPS_WEAPON_AK47, U32_ZERO,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio_a));
    TEST_CHECK_OK(ctx, fps_reload_state_start(&state_b, FPS_WEAPON_AK47, U32_ZERO,
        TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio_b));

    uint32_t mag_a = U32_ZERO;
    uint32_t res_a = TEST_RELOAD_RESERVE_PLENTY;
    FpsReloadEventBatch batch_a = {0};
    TEST_CHECK_OK(ctx, fps_reload_state_step(&state_a, TEST_RELOAD_BIG_DT, &mag_a, &res_a,
        TEST_RELOAD_MAG_CAP, &batch_a));

    uint32_t mag_b = U32_ZERO;
    uint32_t res_b = TEST_RELOAD_RESERVE_PLENTY;
    uint32_t sub_markers[FPS_RELOAD_EVENT_BATCH_CAPACITY] = {0};
    uint32_t sub_marker_count = U32_ZERO;

    for (uint32_t s = U32_ZERO; s < TEST_RELOAD_SUBSTEP_COUNT; s += U32_ONE) {
        FpsReloadEventBatch batch_sub = {0};
        TEST_CHECK_OK(ctx, fps_reload_state_step(&state_b, TEST_RELOAD_SUBSTEP_DT, &mag_b, &res_b,
            TEST_RELOAD_MAG_CAP, &batch_sub));
        for (uint32_t e = U32_ZERO; e < batch_sub.count; e += U32_ONE) {
            if (sub_marker_count < FPS_RELOAD_EVENT_BATCH_CAPACITY) {
                sub_markers[sub_marker_count] = batch_sub.events[e].marker_id;
                sub_marker_count += U32_ONE;
            }
        }
    }

    TEST_CHECK_U32_EQ(ctx, mag_a, mag_b);
    TEST_CHECK_U32_EQ(ctx, res_a, res_b);
    TEST_CHECK_U32_EQ(ctx, mag_a, TEST_RELOAD_MAG_CAP);
    TEST_CHECK_FALSE(ctx, state_a.is_reloading);
    TEST_CHECK_FALSE(ctx, state_b.is_reloading);
    TEST_CHECK_TRUE(ctx, state_a.has_magazine);
    TEST_CHECK_TRUE(ctx, state_b.has_magazine);
    TEST_CHECK_U32_EQ(ctx, batch_a.count, sub_marker_count);
    for (uint32_t i = U32_ZERO; i < batch_a.count; i += U32_ONE) {
        TEST_CHECK_U32_EQ(ctx, batch_a.events[i].marker_id, sub_markers[i]);
    }
}

static void test_cancel_each_stage(TestCaseContext *ctx)
{
    float stage_times[] = {0.05f, 0.25f, 0.45f, 0.65f, 0.90f, 1.20f};
    size_t count = sizeof(stage_times) / sizeof(stage_times[INDEX_FIRST]);
    for (size_t i = INDEX_FIRST; i < count; i += INDEX_STEP) {
        FpsReloadState state = {0};
        TEST_CHECK_OK(ctx, fps_reload_state_init(&state, FPS_WEAPON_AK47, &k_magazine_timeline));
        uint32_t audio = FPS_AUDIO_EVENT_NONE;
        TEST_CHECK_OK(ctx, fps_reload_state_start(&state, FPS_WEAPON_AK47, U32_ZERO,
            TEST_RELOAD_MAG_CAP, TEST_RELOAD_RESERVE_PLENTY, &audio));
        uint32_t mag = U32_ZERO;
        uint32_t res = TEST_RELOAD_RESERVE_PLENTY;
        FpsReloadEventBatch batch = {0};
        TEST_CHECK_OK(ctx, fps_reload_state_step(&state, stage_times[i], &mag, &res, TEST_RELOAD_MAG_CAP, &batch));
        TEST_CHECK_OK(ctx, fps_reload_state_cancel(&state));
        TEST_CHECK_FALSE(ctx, state.is_reloading);
        TEST_CHECK_U32_EQ(ctx, state.stage, FPS_RELOAD_STAGE_IDLE);
        TEST_CHECK_FALSE(ctx, state.mag_in_hand);
    }
}

void test_fps_reload_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_RELOAD_CASE_CANCEL_BEFORE_REMOVE, test_cancel_before_remove},
        {TEST_RELOAD_CASE_CANCEL_AFTER_REMOVE, test_cancel_after_remove},
        {TEST_RELOAD_CASE_SHOTGUN_TUBE, test_shotgun_tube},
        {TEST_RELOAD_CASE_EMPTY_VS_TACTICAL, test_empty_vs_tactical},
        {TEST_RELOAD_CASE_RESERVE_GUARDS, test_reserve_guards},
        {TEST_RELOAD_CASE_INVALID_GUARDS, test_invalid_guards},
        {TEST_RELOAD_CASE_BIG_DT_VS_SUBSTEP, test_big_dt_vs_substep},
        {TEST_RELOAD_CASE_CANCEL_EACH_STAGE, test_cancel_each_stage}
    };
    TestSuiteDesc suite = {TEST_RELOAD_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
