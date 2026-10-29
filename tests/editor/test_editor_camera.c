#include "editor/test_editor_camera.h"
#include <string.h>
#include "core/engine_result.h"
#include "editor/editor_camera.h"
#include "editor/editor_defs.h"
#include "editor/test_editor_camera_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_camera_init_and_modes(TestCaseContext *ctx)
{
    EditorCamera camera;

    TEST_CHECK_OK(ctx, editor_camera_init(&camera, EDITOR_MODE_2D));
    TEST_CHECK_TRUE(ctx, camera.mode == EDITOR_MODE_2D);
    TEST_CHECK_FLOAT_NEAR(ctx, camera.target.x, EDITOR_F32_ZERO, TEST_CAM_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, camera.target.y, EDITOR_F32_ZERO, TEST_CAM_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, camera.target.z, EDITOR_F32_ZERO, TEST_CAM_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_camera_set_mode(&camera, EDITOR_MODE_3D));
    TEST_CHECK_TRUE(ctx, camera.mode == EDITOR_MODE_3D);

    TEST_CHECK_OK(ctx, editor_camera_set_viewport_size(&camera, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H));
    float expected_aspect = TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H;
    TEST_CHECK_FLOAT_NEAR(ctx, camera.aspect_ratio, expected_aspect, TEST_CAM_TOLERANCE);
}

static void test_editor_camera_orbit_pan_zoom(TestCaseContext *ctx)
{
    EditorCamera camera;

    TEST_CHECK_OK(ctx, editor_camera_init(&camera, EDITOR_MODE_3D));

    TEST_CHECK_OK(ctx, editor_camera_orbit(&camera, TEST_CAM_ORBIT_YAW, TEST_CAM_ORBIT_PITCH));
    TEST_CHECK_FLOAT_NEAR(ctx, camera.yaw, EDITOR_CAMERA_DEFAULT_YAW + TEST_CAM_ORBIT_YAW, TEST_CAM_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, camera.pitch, EDITOR_CAMERA_DEFAULT_PITCH + TEST_CAM_ORBIT_PITCH, TEST_CAM_TOLERANCE);

    float initial_dist = camera.distance;
    TEST_CHECK_OK(ctx, editor_camera_zoom(&camera, TEST_CAM_ZOOM_DELTA));
    TEST_CHECK_FLOAT_NEAR(ctx, camera.distance, initial_dist - TEST_CAM_ZOOM_DELTA, TEST_CAM_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_camera_pan(&camera, TEST_CAM_PAN_DELTA_X, TEST_CAM_PAN_DELTA_Y));

    TEST_CHECK_OK(ctx, editor_camera_set_mode(&camera, EDITOR_MODE_2D));
    float initial_ortho = camera.ortho_size;
    TEST_CHECK_OK(ctx, editor_camera_zoom(&camera, TEST_CAM_ZOOM_DELTA));
    TEST_CHECK_FLOAT_NEAR(ctx, camera.ortho_size, initial_ortho - TEST_CAM_ZOOM_DELTA, TEST_CAM_TOLERANCE);
}

static void test_editor_camera_screen_to_ray(TestCaseContext *ctx)
{
    EditorCamera camera;

    TEST_CHECK_OK(ctx, editor_camera_init(&camera, EDITOR_MODE_3D));
    TEST_CHECK_OK(ctx, editor_camera_set_viewport_size(&camera, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H));

    Ray3 ray;
    memset(&ray, (int)EDITOR_U32_ZERO, sizeof(Ray3));
    TEST_CHECK_OK(ctx, editor_camera_screen_to_ray(&camera, TEST_CAM_SCREEN_CENTER_X, TEST_CAM_SCREEN_CENTER_Y, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &ray));

    float dir_len = vec3_length(ray.direction);
    TEST_CHECK_FLOAT_NEAR(ctx, dir_len, EDITOR_F32_ONE, TEST_CAM_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_camera_set_mode(&camera, EDITOR_MODE_2D));
    TEST_CHECK_OK(ctx, editor_camera_screen_to_ray(&camera, TEST_CAM_SCREEN_CENTER_X, TEST_CAM_SCREEN_CENTER_Y, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &ray));
    TEST_CHECK_FLOAT_NEAR(ctx, ray.direction.z, -EDITOR_F32_ONE, TEST_CAM_TOLERANCE);
}

static void test_editor_camera_invalid_arguments(TestCaseContext *ctx)
{
    EditorCamera camera;
    Ray3 ray;

    TEST_CHECK_RESULT(ctx, editor_camera_init(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_set_mode(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_set_viewport_size(NULL, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_set_viewport_size(&camera, -TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_pan(NULL, TEST_CAM_PAN_DELTA_X, TEST_CAM_PAN_DELTA_Y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_orbit(NULL, TEST_CAM_ORBIT_YAW, TEST_CAM_ORBIT_PITCH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_zoom(NULL, TEST_CAM_ZOOM_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_update_matrices(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_screen_to_ray(NULL, TEST_CAM_SCREEN_CENTER_X, TEST_CAM_SCREEN_CENTER_Y, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &ray), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_screen_to_ray(&camera, TEST_CAM_SCREEN_CENTER_X, TEST_CAM_SCREEN_CENTER_Y, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_camera_cases[] = {
    {TEST_CASE_EDITOR_CAMERA_INIT, test_editor_camera_init_and_modes},
    {TEST_CASE_EDITOR_CAMERA_ORBIT_ZOOM, test_editor_camera_orbit_pan_zoom},
    {TEST_CASE_EDITOR_CAMERA_RAY, test_editor_camera_screen_to_ray},
    {TEST_CASE_EDITOR_CAMERA_INVALID, test_editor_camera_invalid_arguments}
};

void test_editor_camera_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_CAMERA_SUITE_NAME;
    suite.cases = k_editor_camera_cases;
    suite.case_count = sizeof(k_editor_camera_cases) / sizeof(k_editor_camera_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
