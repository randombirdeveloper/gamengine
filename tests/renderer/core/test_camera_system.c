#include "renderer/core/test_camera_system.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "renderer/core/camera_system.h"
#include "renderer/core/test_camera_system_defs.h"

static void test_camera_defaults_and_guards(TestCaseContext *ctx)
{
    CameraComponent cam;
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam, TEST_CAM_ORTHO_SIZE, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H));
    TEST_CHECK_TRUE(ctx, cam.projection_type == CAMERA_PROJECTION_ORTHOGRAPHIC);
    TEST_CHECK_TRUE(ctx, cam.is_active);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(cam.ortho_size, TEST_CAM_ORTHO_SIZE, TEST_CAM_FLOAT_TOLERANCE));

    TEST_CHECK_OK(ctx, camera_component_default_perspective(&cam, TEST_CAM_FOV, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H));
    TEST_CHECK_TRUE(ctx, cam.projection_type == CAMERA_PROJECTION_PERSPECTIVE);
    TEST_CHECK_TRUE(ctx, cam.is_active);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(cam.fov_y_degrees, TEST_CAM_FOV, TEST_CAM_FLOAT_TOLERANCE));

    TEST_CHECK_RESULT(ctx, camera_component_default_ortho(NULL, TEST_CAM_ORTHO_SIZE, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_component_default_perspective(NULL, TEST_CAM_FOV, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_camera_ortho_uniforms_and_picking(TestCaseContext *ctx)
{
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(CAMERA_DIR_FORWARD_X, CAMERA_DIR_FORWARD_Y, TEST_CAM_POS_Z);

    CameraComponent cam;
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam, TEST_CAM_ORTHO_SIZE, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H));
    cam.near_clip = TEST_CAM_NEAR;
    cam.far_clip = TEST_CAM_FAR;

    CameraFrameUniforms uniforms;
    TEST_CHECK_OK(ctx, camera_system_build_frame_uniforms(&tf, &cam, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &uniforms));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(uniforms.view_dir.z, CAMERA_DIR_FORWARD_Z, TEST_CAM_FLOAT_TOLERANCE));

    Vec2 center_screen = { TEST_CAM_CENTER_X, TEST_CAM_CENTER_Y };
    Ray3 center_ray;
    TEST_CHECK_OK(ctx, camera_unproject_screen_to_ray3(&uniforms, center_screen, &center_ray));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center_ray.direction.z, CAMERA_DIR_FORWARD_Z, TEST_CAM_FLOAT_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center_ray.origin.x, CAMERA_DIR_FORWARD_X, TEST_CAM_FLOAT_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center_ray.origin.y, CAMERA_DIR_FORWARD_Y, TEST_CAM_FLOAT_TOLERANCE));

    Vec2 corner_screen = { TEST_CAM_CORNER_X, TEST_CAM_CORNER_Y };
    Ray3 corner_ray;
    TEST_CHECK_OK(ctx, camera_unproject_screen_to_ray3(&uniforms, corner_screen, &corner_ray));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(corner_ray.direction.z, CAMERA_DIR_FORWARD_Z, TEST_CAM_FLOAT_TOLERANCE));
    TEST_CHECK_TRUE(ctx, corner_ray.origin.x < CAMERA_DIR_FORWARD_X);
    TEST_CHECK_TRUE(ctx, corner_ray.origin.y > CAMERA_DIR_FORWARD_Y);
}

static void test_camera_perspective_divergence(TestCaseContext *ctx)
{
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(CAMERA_DIR_FORWARD_X, CAMERA_DIR_FORWARD_Y, TEST_CAM_POS_Z_PERSPECTIVE);

    CameraComponent cam;
    TEST_CHECK_OK(ctx, camera_component_default_perspective(&cam, TEST_CAM_FOV, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H));
    cam.near_clip = TEST_CAM_NEAR;
    cam.far_clip = TEST_CAM_FAR;

    CameraFrameUniforms uniforms;
    TEST_CHECK_OK(ctx, camera_system_build_frame_uniforms(&tf, &cam, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &uniforms));

    Vec2 center_screen = { TEST_CAM_CENTER_X, TEST_CAM_CENTER_Y };
    Ray3 center_ray;
    TEST_CHECK_OK(ctx, camera_unproject_screen_to_ray3(&uniforms, center_screen, &center_ray));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center_ray.direction.z, CAMERA_DIR_FORWARD_Z, TEST_CAM_FLOAT_TOLERANCE));

    Vec2 corner_screen = { TEST_CAM_CORNER_X, TEST_CAM_CORNER_Y };
    Ray3 corner_ray;
    TEST_CHECK_OK(ctx, camera_unproject_screen_to_ray3(&uniforms, corner_screen, &corner_ray));
    TEST_CHECK_TRUE(ctx, corner_ray.direction.x < CAMERA_DIR_FORWARD_X);
    TEST_CHECK_TRUE(ctx, corner_ray.direction.y > CAMERA_DIR_FORWARD_Y);
    TEST_CHECK_TRUE(ctx, corner_ray.direction.z < CAMERA_DIR_FORWARD_Y);
}

static void test_camera_invalid_inputs_and_guards(TestCaseContext *ctx)
{
    Transform3D tf = transform3d_identity();
    CameraComponent cam;
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam, TEST_CAM_ORTHO_SIZE, TEST_CAM_VIEWPORT_W / TEST_CAM_VIEWPORT_H));
    CameraFrameUniforms uniforms;

    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(NULL, &cam, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &uniforms), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(&tf, NULL, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &uniforms), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(&tf, &cam, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(&tf, &cam, CAMERA_FLOAT_ZERO, TEST_CAM_VIEWPORT_H, &uniforms), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(&tf, &cam, TEST_CAM_VIEWPORT_W, CAMERA_FLOAT_ZERO, &uniforms), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    cam.near_clip = TEST_CAM_FAR;
    cam.far_clip = TEST_CAM_NEAR;
    TEST_CHECK_RESULT(ctx, camera_system_build_frame_uniforms(&tf, &cam, TEST_CAM_VIEWPORT_W, TEST_CAM_VIEWPORT_H, &uniforms), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    Vec2 center_screen = { TEST_CAM_CENTER_X, TEST_CAM_CENTER_Y };
    Ray3 ray;
    TEST_CHECK_RESULT(ctx, camera_unproject_screen_to_ray3(NULL, center_screen, &ray), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_unproject_screen_to_ray3(&uniforms, center_screen, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CAMERA_CASES[] = {
    { TEST_CAMERA_CASE_DEFAULTS, test_camera_defaults_and_guards },
    { TEST_CAMERA_CASE_ORTHO, test_camera_ortho_uniforms_and_picking },
    { TEST_CAMERA_CASE_PERSPECTIVE, test_camera_perspective_divergence },
    { TEST_CAMERA_CASE_GUARDS, test_camera_invalid_inputs_and_guards }
};

void test_camera_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CAMERA_SUITE_NAME;
    suite.cases = CAMERA_CASES;
    suite.case_count = sizeof(CAMERA_CASES) / sizeof(CAMERA_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
