#include "game/test_fps_hospital_geometry.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_hospital_geometry.h"
#include "game/test_fps_hospital_geometry_defs.h"

static void test_door_geometry(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
    size_t closed_count = FPS_SZ_ZERO;
    TEST_CHECK_OK(context, fps_hospital_room_solids(&hospital, FPS_U32_ZERO, solids, &closed_count));
    Vec3 eye = hospital.rooms[FPS_U32_ZERO].center;
    eye.y = TEST_HOSPITAL_EYE_HEIGHT;
    Ray3 ray = ray3_create(eye, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    float closed_distance = FPS_F32_ZERO;
    bool hit = false;
    TEST_CHECK_OK(context, fps_hospital_raycast(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, &closed_distance, &hit));
    TEST_CHECK_TRUE(context, hit);
    hospital.doors[FPS_U32_ZERO].is_open = true;
    size_t open_count = FPS_SZ_ZERO;
    TEST_CHECK_OK(context, fps_hospital_room_solids(&hospital, FPS_U32_ZERO, solids, &open_count));
    TEST_CHECK_SIZE_EQ(context, open_count + FPS_SZ_ONE, closed_count);
    float open_distance = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_hospital_raycast(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, &open_distance, &hit));
    TEST_CHECK_TRUE(context, open_distance > closed_distance);
    for (uint32_t room_index = FPS_U32_ZERO; room_index < FPS_HOSPITAL_ROOM_COUNT; room_index += FPS_U32_ONE) {
        TEST_CHECK_OK(context, fps_hospital_room_solids(&hospital, room_index, solids, &open_count));
        TEST_CHECK_TRUE(context, open_count <= FPS_HOSPITAL_SOLID_CAPACITY);
    }
}

static void test_geometry_guards(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
    size_t count = FPS_SZ_ZERO;
    float distance = FPS_F32_ZERO;
    bool hit = false;
    Ray3 ray = {0};
    TEST_CHECK_RESULT(context, fps_hospital_room_solids(NULL, FPS_U32_ZERO, solids, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_room_solids(&hospital, FPS_HOSPITAL_ROOM_COUNT, solids, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_room_solids(&hospital, FPS_U32_ZERO, NULL, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_room_solids(&hospital, FPS_U32_ZERO, solids, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_room_solids(&hospital, FPS_U32_ZERO, solids, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_raycast(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, &distance, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    ray.direction.z = FPS_F32_ONE;
    TEST_CHECK_RESULT(context, fps_hospital_raycast(&hospital, ray, NAN, &distance, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_raycast(NULL, ray, TEST_HOSPITAL_RAY_LENGTH, &distance, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_raycast(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, NULL, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_raycast(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, &distance, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_hospital_geometry_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_HOSPITAL_DOOR_CASE, test_door_geometry},
        {TEST_HOSPITAL_GUARDS_CASE, test_geometry_guards}
    };
    TestSuiteDesc suite = {TEST_HOSPITAL_GEOMETRY_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
