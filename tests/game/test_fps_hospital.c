#include "game/test_fps_hospital.h"
#include <stddef.h>
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/test_fps_hospital_defs.h"
#include "math/math_defs.h"

static void test_fps_hospital_init_case(TestCaseContext *ctx)
{
    FpsHospital hospital;
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    TEST_CHECK_NOT_NULL(ctx, hospital.structure_mesh_path);

    Vec3 spawn = {0};
    TEST_CHECK_OK(ctx, fps_hospital_get_spawn_position(&hospital, &spawn));
    TEST_CHECK_FLOAT_NEAR(ctx, spawn.x, 0.0f, MATH_EPSILON_F32);
}

static void test_fps_hospital_collision_case(TestCaseContext *ctx)
{
    FpsHospital hospital;
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    Vec3 outside = { .x = 100.0f, .y = 0.0f, .z = -100.0f };
    Vec3 corrected = {0};
    TEST_CHECK_OK(ctx, fps_hospital_check_wall_collision(&hospital, outside, 0.5f, &corrected));
    TEST_CHECK_TRUE(ctx, corrected.x <= 36.0f);
    TEST_CHECK_TRUE(ctx, corrected.z >= -36.0f);
}

static void test_fps_hospital_doors_case(TestCaseContext *ctx)
{
    FpsHospital hospital;
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    uint32_t ev = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_hospital_toggle_door(&hospital, 0U, &ev));
    TEST_CHECK_TRUE(ctx, hospital.doors[0].is_open);
    TEST_CHECK_U32_EQ(ctx, ev, FPS_AUDIO_EVENT_EQUIP);

    TEST_CHECK_RESULT(ctx, fps_hospital_toggle_door(&hospital, FPS_HOSPITAL_DOOR_COUNT - 1U, &ev), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_fps_hospital_invalid_case(TestCaseContext *ctx)
{
    Vec3 pos = {0};
    uint32_t room_idx = 0U;
    TEST_CHECK_RESULT(ctx, fps_hospital_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hospital_get_spawn_position(NULL, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hospital_check_wall_collision(NULL, pos, 0.5f, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hospital_toggle_door(NULL, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hospital_get_room_by_position(NULL, pos, &room_idx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    TEST_CHECK_RESULT(ctx, fps_hospital_check_wall_collision(&hospital, pos, NAN, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    hospital.rooms[FPS_U32_ZERO].extents.x = FPS_F32_ZERO;
    TEST_CHECK_RESULT(ctx, fps_hospital_check_wall_collision(&hospital, pos, FPS_F32_HALF, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_fps_hospital_cases[] = {
    {TEST_CASE_FPS_HOSPITAL_INIT, test_fps_hospital_init_case},
    {TEST_CASE_FPS_HOSPITAL_COLLISION, test_fps_hospital_collision_case},
    {TEST_CASE_FPS_HOSPITAL_DOORS, test_fps_hospital_doors_case},
    {TEST_CASE_FPS_HOSPITAL_INVALID, test_fps_hospital_invalid_case}
};

static const TestSuiteDesc k_fps_hospital_suite = {
    TEST_FPS_HOSPITAL_SUITE_NAME,
    k_fps_hospital_cases,
    sizeof(k_fps_hospital_cases) / sizeof(k_fps_hospital_cases[0])
};

void test_fps_hospital_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_hospital_suite);
}
