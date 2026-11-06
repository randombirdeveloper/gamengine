#include "game/test_fps_player.h"
#include <math.h>
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_player.h"
#include "game/test_fps_player_defs.h"
#include "math/math_defs.h"

static void test_fps_player_init_case(TestCaseContext *ctx)
{
    FpsPlayer player;
    Vec3 spawn = { .x = 0.0f, .y = 0.0f, .z = 0.0f };
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));
    TEST_CHECK_U32_EQ(ctx, player.stance, FPS_STANCE_STAND);
    TEST_CHECK_U32_EQ(ctx, player.camera_mode, FPS_CAMERA_FIRST_PERSON);
    TEST_CHECK_U32_EQ(ctx, player.health, FPS_PLAYER_INITIAL_HEALTH);
    TEST_CHECK_TRUE(ctx, player.is_grounded);
}

static void test_fps_player_stance_case(TestCaseContext *ctx)
{
    FpsPlayer player;
    Vec3 spawn = { .x = 0.0f, .y = 0.0f, .z = 0.0f };
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));

    uint32_t ev = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_player_set_stance(&player, FPS_STANCE_CROUCH, &ev));
    TEST_CHECK_U32_EQ(ctx, player.stance, FPS_STANCE_CROUCH);
    TEST_CHECK_U32_EQ(ctx, ev, FPS_AUDIO_EVENT_CROUCH);

    TEST_CHECK_OK(ctx, fps_player_set_stance(&player, FPS_STANCE_PRONE, &ev));
    TEST_CHECK_U32_EQ(ctx, player.stance, FPS_STANCE_PRONE);
    TEST_CHECK_U32_EQ(ctx, ev, FPS_AUDIO_EVENT_PRONE);

    TEST_CHECK_OK(ctx, fps_player_set_stance(&player, FPS_STANCE_SNEAK, &ev));
    TEST_CHECK_U32_EQ(ctx, player.stance, FPS_STANCE_SNEAK);
    TEST_CHECK_FLOAT_NEAR(ctx, player.target_eye_height, FPS_HEIGHT_CROUCH, MATH_EPSILON_F32);

    uint32_t move_ev = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_player_update_movement(&player, 1.0f, 0.0f, false, false, 0.016f, &move_ev));
    TEST_CHECK_FLOAT_NEAR(ctx, player.noise_radius, FPS_NOISE_SNEAK, MATH_EPSILON_F32);
}

static void test_fps_player_camera_case(TestCaseContext *ctx)
{
    FpsPlayer player;
    Vec3 spawn = { .x = 5.0f, .y = 0.0f, .z = 10.0f };
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));

    Vec3 eye_pos = {0};
    TEST_CHECK_OK(ctx, fps_player_get_eye_position(&player, &eye_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, eye_pos.x, 5.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, eye_pos.y, FPS_HEIGHT_STAND, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_player_toggle_camera_mode(&player));
    TEST_CHECK_U32_EQ(ctx, player.camera_mode, FPS_CAMERA_THIRD_PERSON);

    Vec3 cam_pos = {0};
    TEST_CHECK_OK(ctx, fps_player_get_camera_position(&player, &cam_pos));
    TEST_CHECK_TRUE(ctx, cam_pos.z < eye_pos.z);
}

static void test_fps_player_damage_case(TestCaseContext *ctx)
{
    FpsPlayer player;
    Vec3 spawn = { .x = 0.0f, .y = 0.0f, .z = 0.0f };
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));

    uint32_t taken = 0U;
    TEST_CHECK_OK(ctx, fps_player_apply_damage(&player, 30U, 20U, &taken));
    TEST_CHECK_U32_EQ(ctx, taken, 20U);
    TEST_CHECK_U32_EQ(ctx, player.health, 80U);

    player.armor = 50U;
    TEST_CHECK_OK(ctx, fps_player_apply_damage(&player, 30U, 10U, &taken));
    TEST_CHECK_U32_EQ(ctx, taken, 25U);
    TEST_CHECK_U32_EQ(ctx, player.armor, 33U);
    TEST_CHECK_U32_EQ(ctx, player.health, 72U);

    TEST_CHECK_OK(ctx, fps_player_apply_damage(&player, 200U, 0U, &taken));
    TEST_CHECK_U32_EQ(ctx, player.health, 0U);
}

static void test_fps_player_invalid_case(TestCaseContext *ctx)
{
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));
    TEST_CHECK_RESULT(ctx, fps_player_update_look(&player, INFINITY, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_player_update_look(&player, FPS_F32_ZERO, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    uint32_t ev = 0U;
    TEST_CHECK_RESULT(ctx, fps_player_init(NULL, vec3_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_player_set_stance(NULL, FPS_STANCE_STAND, &ev), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_player_toggle_camera_mode(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_player_update_look(NULL, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_player_get_camera_position(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_fps_player_cases[] = {
    {TEST_CASE_FPS_PLAYER_INIT, test_fps_player_init_case},
    {TEST_CASE_FPS_PLAYER_STANCE, test_fps_player_stance_case},
    {TEST_CASE_FPS_PLAYER_CAMERA, test_fps_player_camera_case},
    {TEST_CASE_FPS_PLAYER_DAMAGE, test_fps_player_damage_case},
    {TEST_CASE_FPS_PLAYER_INVALID, test_fps_player_invalid_case}
};

static const TestSuiteDesc k_fps_player_suite = {
    TEST_FPS_PLAYER_SUITE_NAME,
    k_fps_player_cases,
    sizeof(k_fps_player_cases) / sizeof(k_fps_player_cases[0])
};

void test_fps_player_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_player_suite);
}
