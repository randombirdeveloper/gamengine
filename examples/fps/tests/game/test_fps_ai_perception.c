#include "game/test_fps_ai_perception.h"
#include "game/test_fps_tactical_defs.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_ai_perception.h"
#include "game/test_fps_ai_perception_defs.h"

static bool test_mock_raycast_occluded(Vec3 from, Vec3 to, void *user_context)
{
    (void)from;
    (void)to;
    (void)user_context;
    return true;
}

static bool test_mock_raycast_clear(Vec3 from, Vec3 to, void *user_context)
{
    (void)from;
    (void)to;
    (void)user_context;
    return false;
}

static void test_init_defaults(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));
    TEST_CHECK_U32_EQ(ctx, agent.agent_id, TEST_AI_AGENT_ID);
    TEST_CHECK_U32_EQ(ctx, fps_ai_perception_get_state(&agent), FPS_AI_STATE_IDLE);
    TEST_CHECK_TRUE(ctx, agent.current_health_ratio > 0.99f);
    TEST_CHECK_TRUE(ctx, !agent.has_line_of_sight);
}

static void test_sight_cone_and_los(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));

    Vec3 target_in_front = vec3_create(0.0f, 0.0f, TEST_AI_TARGET_DISTANT_Z);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_in_front, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_TRUE(ctx, agent.has_line_of_sight);
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_CHASE);

    Vec3 target_close = vec3_create(0.0f, 0.0f, TEST_AI_TARGET_CLOSE_Z);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_close, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_TRUE(ctx, agent.has_line_of_sight);
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_ATTACK);

    Vec3 target_behind = vec3_create(0.0f, 0.0f, TEST_AI_TARGET_BEHIND_Z);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_behind, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_TRUE(ctx, !agent.has_line_of_sight);

    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_in_front, 0.016f, test_mock_raycast_occluded, NULL));
    TEST_CHECK_TRUE(ctx, !agent.has_line_of_sight);
}

static void test_hearing_and_obstruction(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));

    FpsAiStimulus s_clear = {
        .sound_origin = vec3_create(5.0f, 0.0f, 5.0f),
        .sound_loudness = TEST_AI_SOUND_LOUDNESS,
        .wall_obstructions = 0U,
        .sound_active = true
    };
    TEST_CHECK_OK(ctx, fps_ai_perception_submit_sound(&agent, &s_clear));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_INVESTIGATE);
    TEST_CHECK_TRUE(ctx, agent.investigate_pos.x == 5.0f);

    agent.state = FPS_AI_STATE_IDLE;
    FpsAiStimulus s_blocked = {
        .sound_origin = vec3_create(15.0f, 0.0f, 0.0f),
        .sound_loudness = TEST_AI_SOUND_LOUDNESS,
        .wall_obstructions = TEST_AI_SOUND_OBSTRUCTED_WALLS,
        .sound_active = true
    };
    TEST_CHECK_OK(ctx, fps_ai_perception_submit_sound(&agent, &s_blocked));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_IDLE);
}

static void test_memory_and_search(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));

    Vec3 target_pos = vec3_create(0.0f, 0.0f, 5.0f);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_pos, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_TRUE(ctx, agent.has_line_of_sight);

    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_pos, 0.016f, test_mock_raycast_occluded, NULL));
    TEST_CHECK_TRUE(ctx, !agent.has_line_of_sight);
    TEST_CHECK_TRUE(ctx, agent.memory_timer > 0.0f);
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_SEARCH);

    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target_pos, agent.tuning.memory_duration_sec + 0.1f, test_mock_raycast_occluded, NULL));
    TEST_CHECK_TRUE(ctx, agent.memory_timer <= 0.0f);
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_PATROL);
}

static void test_damage_stagger_dead(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));

    TEST_CHECK_OK(ctx, fps_ai_perception_apply_damage(&agent, 0.2f));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_STAGGER);
    TEST_CHECK_TRUE(ctx, agent.current_health_ratio < 0.85f);

    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, vec3_zero(), agent.tuning.stagger_duration_sec + 0.01f, NULL, NULL));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_CHASE);

    TEST_CHECK_OK(ctx, fps_ai_perception_apply_damage(&agent, 0.6f));
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, vec3_zero(), agent.tuning.stagger_duration_sec + 0.01f, NULL, NULL));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_RETREAT);

    TEST_CHECK_OK(ctx, fps_ai_perception_apply_damage(&agent, 0.5f));
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_DEAD);
    TEST_CHECK_TRUE(ctx, agent.current_health_ratio == 0.0f);
}

static void test_darkness_and_frenzy(TestCaseContext *ctx)
{
    FpsAiPerceptionAgent agent;
    TEST_CHECK_OK(ctx, fps_ai_perception_init(&agent, TEST_AI_AGENT_ID));

    Vec3 target = vec3_create(0.0f, 0.0f, TEST_AI_TARGET_DISTANT_Z);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_TRUE(ctx, agent.has_line_of_sight);

    TEST_CHECK_OK(ctx, fps_ai_perception_set_darkness(&agent, true));
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target, 0.016f, test_mock_raycast_clear, NULL));
    TEST_CHECK_FALSE(ctx, agent.has_line_of_sight);

    TEST_CHECK_OK(ctx, fps_ai_perception_set_frenzy(&agent, true));
    TEST_CHECK_TRUE(ctx, fps_ai_perception_is_frenzy(&agent));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_ai_perception_get_speed_multiplier(&agent), FPS_AI_FRENZY_SPEED_MULT, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, fps_ai_perception_get_damage_multiplier(&agent), FPS_AI_FRENZY_DAMAGE_MULT, 0.001f);
    TEST_CHECK_U32_EQ(ctx, agent.state, FPS_AI_STATE_IDLE);
    TEST_CHECK_OK(ctx, fps_ai_perception_update(&agent, target, TEST_TACTICAL_STEP, test_mock_raycast_clear, NULL));
    TEST_CHECK_FALSE(ctx, agent.has_line_of_sight);
}

static void test_null_guards(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, fps_ai_perception_init(NULL, 1U) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_ai_perception_set_sleep(NULL, true) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_ai_perception_submit_sound(NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_ai_perception_update(NULL, vec3_zero(), 0.01f, NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_ai_perception_apply_damage(NULL, 0.1f) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_ai_cases[] = {
    {TEST_FPS_AI_INIT, test_init_defaults},
    {TEST_FPS_AI_SIGHT_CONE_AND_LOS, test_sight_cone_and_los},
    {TEST_FPS_AI_HEARING_AND_OBSTRUCTION, test_hearing_and_obstruction},
    {TEST_FPS_AI_MEMORY_AND_SEARCH, test_memory_and_search},
    {TEST_FPS_AI_DAMAGE_STAGGER_DEAD, test_damage_stagger_dead},
    {TEST_FPS_AI_DARKNESS_AND_FRENZY, test_darkness_and_frenzy},
    {TEST_FPS_AI_NULL_GUARDS, test_null_guards}
};

void test_fps_ai_perception_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AI_SUITE;
    suite.cases = k_ai_cases;
    suite.case_count = sizeof(k_ai_cases) / sizeof(k_ai_cases[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
