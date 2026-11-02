#include "game/test_fps_hospital_props.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_hospital_props.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_level_settings.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_hospital_props_defs.h"

static void test_props(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital));
    Mat4 model = {0};
    AABB3 bounds = {0};
    for (uint32_t kind = U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += U32_ONE) {
        TEST_CHECK_OK(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, kind, &model, &bounds));
        Vec3 point = aabb3_center(bounds);
        point.y = FPS_F32_ZERO;
        Vec3 corrected = {0};
        TEST_CHECK_OK(context, fps_hospital_check_wall_collision(&hospital, point, FPS_F32_HALF, &corrected));
        TEST_CHECK_TRUE(context, vec3_length_sq(vec3_sub(point, corrected)) > MATH_EPSILON_F32);
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = SIZE_ZERO;
        TEST_CHECK_OK(context, fps_hospital_room_solids(&hospital, U32_ZERO, solids, &count));
        TEST_CHECK_TRUE(context, count <= FPS_HOSPITAL_SOLID_CAPACITY);
    }
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(NULL, U32_ZERO, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, FPS_HOSPITAL_ROOM_COUNT, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, FPS_HOSPITAL_PROP_KIND_COUNT, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    hospital.props[U32_ZERO].placement.w = NAN;
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_hospital_props_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_HOSPITAL_PROPS_CASE, test_props}};
    TestSuiteDesc suite = {TEST_HOSPITAL_PROPS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
