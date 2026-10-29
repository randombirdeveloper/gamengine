#include "renderer/passes_3d/test_camera_controller_3d.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/passes_3d/camera_controller_3d.h"
#include "renderer/passes_3d/test_camera_controller_3d_defs.h"

static void test_camera_controller_3d_lifecycle_and_movement(TestCaseContext *ctx)
{
    Vec3 init_pos = vec3_create(TEST_CAM_INIT_POS_X, TEST_CAM_INIT_POS_Y, TEST_CAM_INIT_POS_Z);
    CameraController3D controller = {0};
    TEST_CHECK_OK(ctx, camera_controller_3d_init(&controller, init_pos, TEST_CAM_FOV, TEST_CAM_ASPECT));
    TEST_CHECK_FLOAT_NEAR(ctx, controller.position.y, TEST_CAM_INIT_POS_Y, TEST_CAM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, controller.fov_y_degrees, TEST_CAM_FOV, TEST_CAM_EPSILON);

    TEST_CHECK_OK(ctx, camera_controller_3d_set_move_speed(&controller, TEST_CAM_SPEED));
    TEST_CHECK_OK(ctx, camera_controller_3d_set_sensitivity(&controller, TEST_CAM_SENSITIVITY));

    TEST_CHECK_OK(ctx, camera_controller_3d_rotate(&controller, TEST_CAM_DELTA_PITCH, TEST_CAM_DELTA_YAW));
    TEST_CHECK_TRUE(ctx, controller.pitch_degrees <= controller.max_pitch);
    TEST_CHECK_TRUE(ctx, controller.pitch_degrees >= controller.min_pitch);

    Vec3 move_fwd = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, -TEST_CAM_MOVE_FORWARD);
    TEST_CHECK_OK(ctx, camera_controller_3d_move_relative(&controller, move_fwd, TEST_CAM_DELTA_T));

    TEST_CHECK_OK(ctx, camera_controller_3d_add_trauma(&controller, TEST_CAM_TRAUMA));
    TEST_CHECK_FLOAT_NEAR(ctx, controller.trauma, TEST_CAM_TRAUMA, TEST_CAM_EPSILON);

    Transform3D trans = {0};
    CameraComponent cam = {0};
    TEST_CHECK_OK(ctx, camera_controller_3d_update(&controller, TEST_CAM_DELTA_T, &trans, &cam));
    TEST_CHECK_TRUE(ctx, cam.is_active);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)cam.projection_type, (uint32_t)CAMERA_PROJECTION_PERSPECTIVE);
}

static void test_camera_controller_3d_unproject_and_guards(TestCaseContext *ctx)
{
    Vec3 init_pos = vec3_create(TEST_CAM_INIT_POS_X, TEST_CAM_INIT_POS_Y, TEST_CAM_INIT_POS_Z);
    CameraController3D controller = {0};
    TEST_CHECK_OK(ctx, camera_controller_3d_init(&controller, init_pos, TEST_CAM_FOV, TEST_CAM_ASPECT));

    Vec2 screen_pos = vec2_create(TEST_CAM_SCREEN_MID_X, TEST_CAM_SCREEN_MID_Y);
    Vec2 screen_size = vec2_create(TEST_CAM_SCREEN_W, TEST_CAM_SCREEN_H);
    Ray3 ray = {0};

    TEST_CHECK_OK(ctx, camera_controller_3d_unproject_ray(&controller, screen_pos, screen_size, &ray));
    TEST_CHECK_FLOAT_NEAR(ctx, ray.origin.y, TEST_CAM_INIT_POS_Y, TEST_CAM_EPSILON);
    TEST_CHECK_TRUE(ctx, ray.direction.z < PASSES_3D_FLOAT_ZERO);

    Transform3D trans = {0};
    CameraComponent cam = {0};
    TEST_CHECK_RESULT(ctx, camera_controller_3d_init(NULL, init_pos, TEST_CAM_FOV, TEST_CAM_ASPECT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_set_move_speed(NULL, TEST_CAM_SPEED), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_set_move_speed(&controller, TEST_CAM_BAD_NEG), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_set_sensitivity(&controller, TEST_CAM_BAD_NEG), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_set_pitch_limits(&controller, CAMERA_3D_MAX_PITCH, CAMERA_3D_MIN_PITCH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_rotate(NULL, TEST_CAM_DELTA_PITCH, TEST_CAM_DELTA_YAW), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_update(NULL, TEST_CAM_DELTA_T, &trans, &cam), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, camera_controller_3d_unproject_ray(NULL, screen_pos, screen_size, &ray), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CAM_3D_CASES[] = {
    { TEST_CAM_3D_CASE_LIFECYCLE, test_camera_controller_3d_lifecycle_and_movement },
    { TEST_CAM_3D_CASE_UNPROJECT, test_camera_controller_3d_unproject_and_guards }
};

void test_camera_controller_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CAM_3D_SUITE_NAME;
    suite.cases = CAM_3D_CASES;
    suite.case_count = sizeof(CAM_3D_CASES) / sizeof(CAM_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
