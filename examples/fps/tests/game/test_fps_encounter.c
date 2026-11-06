#include "game/test_fps_encounter.h"
#include <string.h>
#include "game/fps_encounter.h"
#include "game/test_fps_encounter_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_trigger(TestCaseContext *ctx)
{
    FpsEncounterDesc desc = {
        .encounter_id = TEST_FPS_ENC_ID_WARD,
        .section_id = 3u,
        .trigger_min = {-10.0f, -2.0f, -10.0f},
        .trigger_max = {10.0f, 4.0f, 10.0f},
        .max_concurrent = 4u,
        .wave_count = 1u,
        .linked_door_id = TEST_FPS_ENC_DOOR_ID,
        .checkpoint_id = 1u,
        .is_boss = false
    };
    desc.waves[0].spawn_count = 2u;

    FpsEncounterState state;
    TEST_CHECK_OK(ctx, fps_encounter_init(&state, &desc));
    TEST_CHECK_FALSE(ctx, state.is_active);
    TEST_CHECK_FALSE(ctx, state.doors_locked);
    TEST_CHECK_U32_EQ(ctx, state.tension_level, FPS_TENSION_CALM);

    TEST_CHECK_OK(ctx, fps_encounter_trigger(&state, &desc));
    TEST_CHECK_TRUE(ctx, state.is_active);
    TEST_CHECK_TRUE(ctx, state.doors_locked);
    TEST_CHECK_U32_EQ(ctx, state.tension_level, FPS_TENSION_COMBAT);
    TEST_CHECK_U32_EQ(ctx, state.active_enemies, 2u);
}

static void test_waves_and_complete(TestCaseContext *ctx)
{
    FpsEncounterDesc desc = {
        .encounter_id = TEST_FPS_ENC_ID_WARD,
        .section_id = 3u,
        .trigger_min = {-5.0f, -1.0f, -5.0f},
        .trigger_max = {5.0f, 3.0f, 5.0f},
        .max_concurrent = 4u,
        .wave_count = 2u,
        .linked_door_id = TEST_FPS_ENC_DOOR_ID,
        .checkpoint_id = 1u,
        .is_boss = true
    };
    desc.waves[0].spawn_count = 2u;
    desc.waves[1].spawn_count = 1u;

    FpsEncounterState state;
    TEST_CHECK_OK(ctx, fps_encounter_init(&state, &desc));
    TEST_CHECK_OK(ctx, fps_encounter_trigger(&state, &desc));
    TEST_CHECK_U32_EQ(ctx, state.tension_level, FPS_TENSION_BOSS);

    TEST_CHECK_OK(ctx, fps_encounter_record_kill(&state, &desc, FPS_MONSTER_ARCHETYPE_ZOMBIE));
    TEST_CHECK_U32_EQ(ctx, state.current_wave, 0u);
    TEST_CHECK_U32_EQ(ctx, state.active_enemies, 1u);

    TEST_CHECK_OK(ctx, fps_encounter_record_kill(&state, &desc, FPS_MONSTER_ARCHETYPE_ZOMBIE));
    TEST_CHECK_U32_EQ(ctx, state.current_wave, 1u);
    TEST_CHECK_U32_EQ(ctx, state.active_enemies, 1u);

    TEST_CHECK_OK(ctx, fps_encounter_record_kill(&state, &desc, FPS_MONSTER_ARCHETYPE_BRUTE));
    TEST_CHECK_TRUE(ctx, state.is_completed);
    TEST_CHECK_FALSE(ctx, state.is_active);
    TEST_CHECK_FALSE(ctx, state.doors_locked);
    TEST_CHECK_U32_EQ(ctx, state.tension_level, FPS_TENSION_CALM);
}

static void test_trigger_bounds(TestCaseContext *ctx)
{
    FpsEncounterDesc desc = {
        .trigger_min = {0.0f, 0.0f, 0.0f},
        .trigger_max = {10.0f, 5.0f, 10.0f}
    };
    Vec3 inside = {5.0f, 2.0f, 5.0f};
    Vec3 outside = {15.0f, 2.0f, 5.0f};

    TEST_CHECK_TRUE(ctx, fps_encounter_check_player_trigger(&desc, inside));
    TEST_CHECK_FALSE(ctx, fps_encounter_check_player_trigger(&desc, outside));
}

static void test_enc_null_guards(TestCaseContext *ctx)
{
    FpsEncounterState state;
    FpsEncounterDesc desc = {0};
    Vec3 p = {0};

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_init(NULL, &desc)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_init(&state, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_trigger(NULL, &desc)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_trigger(&state, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_record_kill(NULL, &desc, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_encounter_record_kill(&state, NULL, 0u)));
    TEST_CHECK_FALSE(ctx, fps_encounter_check_player_trigger(NULL, p));
    TEST_CHECK_U32_EQ(ctx, fps_encounter_get_spawn_budget(NULL, &desc), 0u);
}

static const TestCaseDesc k_cases[] = {
    {TEST_FPS_ENC_INIT_AND_TRIGGER, test_init_and_trigger},
    {TEST_FPS_ENC_WAVES_AND_COMPLETE, test_waves_and_complete},
    {TEST_FPS_ENC_TRIGGER_BOUNDS, test_trigger_bounds},
    {TEST_FPS_ENC_NULL_GUARDS, test_enc_null_guards}
};

void test_fps_encounter_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_ENCOUNTER_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_FPS_ENC_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
