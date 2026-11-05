#include "game/test_fps_hospital_motion.h"
#include <float.h>
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital_motion.h"
#include "game/test_fps_hospital_motion_defs.h"

static FpsHospital create_hospital(void)
{
    FpsHospital hospital = {0};
    for (uint32_t room = U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += U32_ONE) {
        hospital.rooms[room].center = vec3_create(TEST_MOTION_REMOTE_CENTER, FPS_F32_ZERO, TEST_MOTION_REMOTE_CENTER);
        hospital.rooms[room].extents = vec3_create(FPS_F32_TWO, FPS_F32_TWO, FPS_F32_TWO);
    }
    hospital.rooms[U32_ZERO].center = vec3_zero();
    hospital.rooms[U32_ZERO].extents = vec3_create(TEST_MOTION_ROOM_EXTENT, FPS_F32_TWO, TEST_MOTION_ROOM_EXTENT);
    for (uint32_t door = U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += U32_ONE) {
        hospital.doors[door].position = vec3_create(TEST_MOTION_REMOTE_CENTER, FPS_F32_ZERO, TEST_MOTION_REMOTE_CENTER);
    }
    hospital.doors[U32_ZERO].position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_MOTION_ROOM_EXTENT);
    return hospital;
}

static void test_sweep(TestCaseContext *context)
{
    FpsHospital hospital = create_hospital();
    Vec3 result = {0};
    Vec3 desired = vec3_create(TEST_MOTION_LARGE_STEP, FPS_F32_ONE, TEST_MOTION_SLIDE_STEP);
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), desired, FPS_F32_HALF, &result));
    float wall = TEST_MOTION_ROOM_EXTENT - FPS_HOSPITAL_WALL_HALF_THICK - FPS_F32_HALF;
    TEST_CHECK_TRUE(context, fabsf(result.x - wall) < TEST_MOTION_EPSILON);
    TEST_CHECK_TRUE(context, fabsf(result.z - TEST_MOTION_SLIDE_STEP) < TEST_MOTION_EPSILON);
    TEST_CHECK_TRUE(context, result.y == desired.y);
    Vec3 boundary = result;
    desired.x = wall;
    desired.z = -TEST_MOTION_SLIDE_STEP;
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, boundary, desired, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, fabsf(result.z - desired.z) < TEST_MOTION_EPSILON);
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, result, vec3_zero(), FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, vec3_length_sq(result) < TEST_MOTION_EPSILON);
    desired = vec3_create(-TEST_MOTION_LARGE_STEP, FPS_F32_ZERO, -TEST_MOTION_LARGE_STEP);
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), desired, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, fabsf(result.x + wall) < TEST_MOTION_EPSILON);
    TEST_CHECK_TRUE(context, fabsf(result.z + wall) < TEST_MOTION_EPSILON);
    Vec3 penetrating = vec3_create(TEST_MOTION_ROOM_EXTENT, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, penetrating, penetrating, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, fabsf(result.x - TEST_MOTION_ROOM_EXTENT) >= FPS_F32_HALF);
}

static void test_doors_and_props(TestCaseContext *context)
{
    FpsHospital hospital = create_hospital();
    Vec3 desired = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_MOTION_LARGE_STEP);
    Vec3 result = {0};
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), desired, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, result.z < TEST_MOTION_ROOM_EXTENT);
    hospital.doors[U32_ZERO].is_open = true;
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), desired, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, fabsf(result.z - desired.z) < TEST_MOTION_EPSILON);
    hospital.has_props = true;
    for (uint32_t kind = U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += U32_ONE) {
        hospital.props[kind].dimensions = vec3_create(TEST_MOTION_PROP_DIMENSION, TEST_MOTION_PROP_DIMENSION, TEST_MOTION_PROP_DIMENSION);
        hospital.props[kind].placement = vec4_create(FPS_F32_ZERO, TEST_MOTION_PROP_OFFSET, FPS_F32_ZERO, FPS_F32_ONE);
    }
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), desired, FPS_F32_HALF, &result));
    TEST_CHECK_TRUE(context, result.z < TEST_MOTION_PROP_OFFSET);
}

static void test_guards(TestCaseContext *context)
{
    FpsHospital hospital = create_hospital();
    Vec3 sentinel = vec3_create(FPS_F32_ONE, FPS_F32_TWO, TEST_MOTION_SLIDE_STEP);
    Vec3 result = sentinel;
    Vec3 invalid = vec3_create(NAN, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(NULL, vec3_zero(), vec3_zero(), FPS_F32_HALF, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, invalid, vec3_zero(), FPS_F32_HALF, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), invalid, FPS_F32_HALF, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), vec3_zero(), NAN, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), vec3_zero(), -FPS_F32_ONE, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), vec3_zero(), FLT_MAX, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), vec3_zero(), FPS_F32_HALF, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    hospital.rooms[U32_ZERO].extents.x = FPS_F32_ZERO;
    TEST_CHECK_RESULT(context, fps_hospital_resolve_movement(&hospital, vec3_zero(), vec3_zero(), FPS_F32_HALF, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(context, result.x == sentinel.x && result.y == sentinel.y && result.z == sentinel.z);
}

void test_fps_hospital_motion_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MOTION_SWEEP, test_sweep},
        {TEST_MOTION_DOORS, test_doors_and_props},
        {TEST_MOTION_GUARDS, test_guards}
    };
    TestSuiteDesc suite = {TEST_MOTION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
