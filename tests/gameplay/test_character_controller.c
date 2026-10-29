#include "gameplay/test_character_controller.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "gameplay/character_controller.h"
#include "gameplay/gameplay_defs.h"
#include "gameplay/test_character_controller_defs.h"

static void test_character_controller_init_and_modes(TestCaseContext *ctx)
{
    CharacterControllerConfig config;
    TEST_CHECK_OK(ctx, character_controller_get_default_config(&config));

    CharacterControllerState state;
    TEST_CHECK_OK(ctx, character_controller_init(&state, &config));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)state.mode, (uint32_t)MOVEMENT_MODE_IDLE);
    TEST_CHECK_FALSE(ctx, state.is_sprinting);
    TEST_CHECK_TRUE(ctx, state.is_grounded);
    TEST_CHECK_TRUE(ctx, state.stamina == config.max_stamina);
}

static void test_character_controller_sprint_and_stamina(TestCaseContext *ctx)
{
    CharacterControllerConfig config;
    TEST_CHECK_OK(ctx, character_controller_get_default_config(&config));

    CharacterControllerState state;
    TEST_CHECK_OK(ctx, character_controller_init(&state, &config));

    Vec3 move_dir = vec3_create(TEST_CTRL_INPUT_X, GAMEPLAY_F32_ZERO, TEST_CTRL_INPUT_Z);
    TEST_CHECK_OK(ctx, character_controller_update(&state, &config, move_dir, true, TEST_CTRL_DELTA_TIME));

    TEST_CHECK_TRUE(ctx, state.is_sprinting);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)state.mode, (uint32_t)MOVEMENT_MODE_SPRINT);
    TEST_CHECK_TRUE(ctx, state.stamina < config.max_stamina);

    Vec3 zero_dir = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    for (uint32_t i = GAMEPLAY_U32_ZERO; i < (uint32_t)100U; ++i) {
        TEST_CHECK_OK(ctx, character_controller_update(&state, &config, zero_dir, false, TEST_CTRL_DELTA_TIME));
    }
    TEST_CHECK_U32_EQ(ctx, (uint32_t)state.mode, (uint32_t)MOVEMENT_MODE_IDLE);
    TEST_CHECK_FALSE(ctx, state.is_sprinting);
    TEST_CHECK_TRUE(ctx, state.stamina == config.max_stamina);
}

static void test_character_controller_jump_and_gravity(TestCaseContext *ctx)
{
    CharacterControllerConfig config;
    TEST_CHECK_OK(ctx, character_controller_get_default_config(&config));

    CharacterControllerState state;
    TEST_CHECK_OK(ctx, character_controller_init(&state, &config));

    TEST_CHECK_OK(ctx, character_controller_jump(&state, TEST_CTRL_JUMP_FORCE));
    TEST_CHECK_FALSE(ctx, state.is_grounded);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)state.mode, (uint32_t)MOVEMENT_MODE_AIRBORNE);

    Vec3 zero_dir = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    for (uint32_t i = GAMEPLAY_U32_ZERO; i < (uint32_t)100U; ++i) {
        TEST_CHECK_OK(ctx, character_controller_update(&state, &config, zero_dir, false, TEST_CTRL_DELTA_TIME));
        if (state.is_grounded) {
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, state.is_grounded);

    Vec3 teleport_pos = vec3_create(TEST_CTRL_INPUT_X, TEST_CTRL_INPUT_X, TEST_CTRL_INPUT_X);
    TEST_CHECK_OK(ctx, character_controller_teleport(&state, teleport_pos));
    TEST_CHECK_TRUE(ctx, state.position.x == TEST_CTRL_INPUT_X);
}

static void test_character_controller_invalid_arguments(TestCaseContext *ctx)
{
    CharacterControllerConfig config;
    TEST_CHECK_OK(ctx, character_controller_get_default_config(&config));

    CharacterControllerState state;
    TEST_CHECK_OK(ctx, character_controller_init(&state, &config));

    TEST_CHECK_RESULT(ctx, character_controller_get_default_config(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_init(NULL, &config), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_init(&state, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    Vec3 zero_dir = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    TEST_CHECK_RESULT(ctx, character_controller_update(NULL, &config, zero_dir, false, TEST_CTRL_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_update(&state, NULL, zero_dir, false, TEST_CTRL_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_update(&state, &config, zero_dir, false, GAMEPLAY_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, character_controller_jump(NULL, TEST_CTRL_JUMP_FORCE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_jump(&state, GAMEPLAY_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, character_controller_teleport(NULL, zero_dir), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_ctrl_cases[] = {
    {TEST_CASE_CTRL_INIT, test_character_controller_init_and_modes},
    {TEST_CASE_CTRL_SPRINT, test_character_controller_sprint_and_stamina},
    {TEST_CASE_CTRL_JUMP, test_character_controller_jump_and_gravity},
    {TEST_CASE_CTRL_INVALID, test_character_controller_invalid_arguments}
};

void test_character_controller_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)GAMEPLAY_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_CONTROLLER_SUITE_NAME;
    suite.cases = k_ctrl_cases;
    suite.case_count = sizeof(k_ctrl_cases) / sizeof(k_ctrl_cases[GAMEPLAY_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
