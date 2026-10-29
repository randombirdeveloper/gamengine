#include "renderer/passes_2d/test_camera_controller_2d.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/passes_2d/camera_controller_2d.h"
#include "renderer/passes_2d/test_camera_controller_2d_defs.h"

static void test_camera_controller_lifecycle_and_target_follow(TestCaseContext *ctx)
{
    CameraController2D cam;
    TEST_CHECK_RESULT(ctx, camera_controller_2d_init(NULL, vec2_zero(), TEST_CAM_ORTHO_SIZE, TEST_CAM_ASPECT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_2d_init(&cam, vec2_zero(), -CAMERA_2D_FLOAT_ONE, TEST_CAM_ASPECT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, camera_controller_2d_init(&cam, vec2_zero(), TEST_CAM_ORTHO_SIZE, TEST_CAM_ASPECT));
    TEST_CHECK_FLOAT_NEAR(ctx, cam.position.x, CAMERA_2D_FLOAT_ZERO, CAMERA_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, cam.position.y, CAMERA_2D_FLOAT_ZERO, CAMERA_2D_EPSILON);

    TEST_CHECK_OK(ctx, camera_controller_2d_set_deadzone(&cam, vec2_create(TEST_CAM_DEADZONE, TEST_CAM_DEADZONE)));
    TEST_CHECK_OK(ctx, camera_controller_2d_set_target(&cam, vec2_create(TEST_CAM_TARGET_X, TEST_CAM_TARGET_Y)));

    Transform3D tf;
    CameraComponent comp;
    for (uint32_t i = TEST_CAM_U32_ZERO; i < TEST_CAM_STEPS; ++i) {
        TEST_CHECK_OK(ctx, camera_controller_2d_update(&cam, TEST_CAM_DT, &tf, &comp));
    }

    TEST_CHECK_TRUE(ctx, cam.position.x > CAMERA_2D_FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, cam.position.y > CAMERA_2D_FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.ortho_size, TEST_CAM_ORTHO_SIZE, CAMERA_2D_EPSILON);
}

static void test_camera_controller_bounds_pixel_snap_and_trauma(TestCaseContext *ctx)
{
    CameraController2D cam;
    TEST_CHECK_OK(ctx, camera_controller_2d_init(&cam, vec2_zero(), TEST_CAM_ORTHO_SIZE, TEST_CAM_ASPECT));

    Vec2 min_b = vec2_create(TEST_CAM_BOUND_MIN, TEST_CAM_BOUND_MIN);
    Vec2 max_b = vec2_create(TEST_CAM_BOUND_MAX, TEST_CAM_BOUND_MAX);
    TEST_CHECK_OK(ctx, camera_controller_2d_set_bounds(&cam, min_b, max_b));

    TEST_CHECK_OK(ctx, camera_controller_2d_set_target(&cam, vec2_create(TEST_CAM_FAR_TARGET, TEST_CAM_FAR_TARGET)));

    Transform3D tf;
    CameraComponent comp;
    for (uint32_t i = TEST_CAM_U32_ZERO; i < TEST_CAM_STEPS; ++i) {
        TEST_CHECK_OK(ctx, camera_controller_2d_update(&cam, TEST_CAM_DT, &tf, &comp));
    }

    float half_h = TEST_CAM_ORTHO_SIZE * CAMERA_2D_FLOAT_HALF;
    float half_w = half_h * TEST_CAM_ASPECT;
    float max_allowed_x = TEST_CAM_BOUND_MAX - half_w;
    float max_allowed_y = TEST_CAM_BOUND_MAX - half_h;

    TEST_CHECK_TRUE(ctx, cam.position.x <= max_allowed_x + CAMERA_2D_EPSILON);
    TEST_CHECK_TRUE(ctx, cam.position.y <= max_allowed_y + CAMERA_2D_EPSILON);

    cam.pixel_snap = true;
    TEST_CHECK_OK(ctx, camera_controller_2d_update(&cam, TEST_CAM_DT, &tf, &comp));

    TEST_CHECK_OK(ctx, camera_controller_2d_add_trauma(&cam, TEST_CAM_TRAUMA));
    TEST_CHECK_TRUE(ctx, cam.trauma > CAMERA_2D_FLOAT_ZERO);

    for (uint32_t i = TEST_CAM_U32_ZERO; i < TEST_CAM_STEPS; ++i) {
        TEST_CHECK_OK(ctx, camera_controller_2d_update(&cam, TEST_CAM_DT, &tf, &comp));
    }
    TEST_CHECK_TRUE(ctx, cam.trauma < TEST_CAM_TRAUMA);
}

static const TestCaseDesc CAMERA_2D_CASES[] = {
    { TEST_CAM_2D_CASE_FOLLOW, test_camera_controller_lifecycle_and_target_follow },
    { TEST_CAM_2D_CASE_BOUNDS, test_camera_controller_bounds_pixel_snap_and_trauma }
};

void test_camera_controller_2d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_CAM_2D_SUITE,
        .cases = CAMERA_2D_CASES,
        .case_count = sizeof(CAMERA_2D_CASES) / sizeof(CAMERA_2D_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
