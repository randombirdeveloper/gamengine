#include "editor/test_editor_gizmo.h"
#include <string.h>
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_gizmo.h"
#include "editor/test_editor_gizmo_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_gizmo_init_and_transform(TestCaseContext *ctx)
{
    EditorGizmo gizmo;

    TEST_CHECK_OK(ctx, editor_gizmo_init(&gizmo));
    TEST_CHECK_TRUE(ctx, gizmo.tool == EDITOR_TOOL_TRANSLATE);
    TEST_CHECK_TRUE(ctx, gizmo.mode == EDITOR_MODE_2D);
    TEST_CHECK_TRUE(ctx, gizmo.active_axis == EDITOR_GIZMO_AXIS_NONE);
    TEST_CHECK_TRUE(ctx, gizmo.hovered_axis == EDITOR_GIZMO_AXIS_NONE);

    Vec3 pos = vec3_create(TEST_GIZMO_POS_X, TEST_GIZMO_POS_Y, TEST_GIZMO_POS_Z);
    Quat rot = quat_identity();
    Vec3 scale = vec3_one();

    TEST_CHECK_OK(ctx, editor_gizmo_set_transform(&gizmo, pos, rot, scale));
    TEST_CHECK_FLOAT_NEAR(ctx, gizmo.position.x, TEST_GIZMO_POS_X, TEST_GIZMO_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, gizmo.position.y, TEST_GIZMO_POS_Y, TEST_GIZMO_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, gizmo.position.z, TEST_GIZMO_POS_Z, TEST_GIZMO_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_gizmo_set_tool(&gizmo, EDITOR_TOOL_ROTATE));
    TEST_CHECK_TRUE(ctx, gizmo.tool == EDITOR_TOOL_ROTATE);

    TEST_CHECK_OK(ctx, editor_gizmo_set_mode(&gizmo, EDITOR_MODE_3D));
    TEST_CHECK_TRUE(ctx, gizmo.mode == EDITOR_MODE_3D);
}

static void test_editor_gizmo_hit_testing(TestCaseContext *ctx)
{
    EditorGizmo gizmo;

    TEST_CHECK_OK(ctx, editor_gizmo_init(&gizmo));
    TEST_CHECK_OK(ctx, editor_gizmo_set_mode(&gizmo, EDITOR_MODE_3D));

    Ray3 ray_x = ray3_create(vec3_create(TEST_GIZMO_HIT_OFFSET_X, EDITOR_F32_ZERO, TEST_GIZMO_RAY_OFFSET_Z), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, -EDITOR_F32_ONE));
    EditorGizmoAxis axis = EDITOR_GIZMO_AXIS_NONE;
    float dist = EDITOR_F32_ZERO;

    TEST_CHECK_OK(ctx, editor_gizmo_test_ray(&gizmo, ray_x, &axis, &dist));
    TEST_CHECK_TRUE(ctx, axis == EDITOR_GIZMO_AXIS_X);
    TEST_CHECK_FLOAT_NEAR(ctx, dist, TEST_GIZMO_RAY_OFFSET_Z, TEST_GIZMO_TOLERANCE);

    Ray3 ray_y = ray3_create(vec3_create(EDITOR_F32_ZERO, TEST_GIZMO_HIT_OFFSET_X, TEST_GIZMO_RAY_OFFSET_Z), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, -EDITOR_F32_ONE));
    TEST_CHECK_OK(ctx, editor_gizmo_test_ray(&gizmo, ray_y, &axis, &dist));
    TEST_CHECK_TRUE(ctx, axis == EDITOR_GIZMO_AXIS_Y);

    Ray3 ray_miss = ray3_create(vec3_create(TEST_GIZMO_POS_X, TEST_GIZMO_POS_Y, TEST_GIZMO_RAY_OFFSET_Z), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, -EDITOR_F32_ONE));
    TEST_CHECK_OK(ctx, editor_gizmo_test_ray(&gizmo, ray_miss, &axis, &dist));
    TEST_CHECK_TRUE(ctx, axis == EDITOR_GIZMO_AXIS_NONE);
}

static void test_editor_gizmo_active_axis(TestCaseContext *ctx)
{
    EditorGizmo gizmo;

    TEST_CHECK_OK(ctx, editor_gizmo_init(&gizmo));
    TEST_CHECK_OK(ctx, editor_gizmo_set_active_axis(&gizmo, EDITOR_GIZMO_AXIS_X));
    TEST_CHECK_TRUE(ctx, gizmo.active_axis == EDITOR_GIZMO_AXIS_X);

    TEST_CHECK_OK(ctx, editor_gizmo_set_active_axis(&gizmo, EDITOR_GIZMO_AXIS_NONE));
    TEST_CHECK_TRUE(ctx, gizmo.active_axis == EDITOR_GIZMO_AXIS_NONE);
}

static void test_editor_gizmo_invalid_arguments(TestCaseContext *ctx)
{
    EditorGizmo gizmo;
    Vec3 pos = vec3_zero();
    Quat rot = quat_identity();
    Vec3 scale = vec3_one();
    Ray3 ray = ray3_create(pos, vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, -EDITOR_F32_ONE));
    EditorGizmoAxis axis = EDITOR_GIZMO_AXIS_NONE;
    float dist = EDITOR_F32_ZERO;

    TEST_CHECK_RESULT(ctx, editor_gizmo_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_set_transform(NULL, pos, rot, scale), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_set_tool(NULL, EDITOR_TOOL_TRANSLATE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_set_mode(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_test_ray(NULL, ray, &axis, &dist), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_test_ray(&gizmo, ray, NULL, &dist), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_test_ray(&gizmo, ray, &axis, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_gizmo_set_active_axis(NULL, EDITOR_GIZMO_AXIS_X), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_gizmo_cases[] = {
    {TEST_CASE_EDITOR_GIZMO_INIT, test_editor_gizmo_init_and_transform},
    {TEST_CASE_EDITOR_GIZMO_HIT_TEST, test_editor_gizmo_hit_testing},
    {TEST_CASE_EDITOR_GIZMO_ACTIVE, test_editor_gizmo_active_axis},
    {TEST_CASE_EDITOR_GIZMO_INVALID, test_editor_gizmo_invalid_arguments}
};

void test_editor_gizmo_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_GIZMO_SUITE_NAME;
    suite.cases = k_editor_gizmo_cases;
    suite.case_count = sizeof(k_editor_gizmo_cases) / sizeof(k_editor_gizmo_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
