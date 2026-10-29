#include "editor/test_editor_camera_controller.h"
#include <string.h>
#include "editor/editor_camera_controller.h"
#include "editor/test_editor_camera_controller_defs.h"
#include "framework/test_assertions.h"

static void test_cam_ctrl_init_state(TestCaseContext *ctx)
{
    EditorCamera cam;
    TEST_CHECK_OK(ctx, editor_camera_init(&cam, EDITOR_MODE_3D));
    EditorCameraController ctrl;
    EngineResult res = editor_camera_controller_init(&ctrl, &cam);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_camera_controller_is_navigating(&ctrl));
    TEST_CHECK_TRUE(ctx, ctrl.nav_state == CAM_NAV_STATE_IDLE);
}

static void test_cam_ctrl_orbit_navigation(TestCaseContext *ctx)
{
    EditorCamera cam;
    TEST_CHECK_OK(ctx, editor_camera_init(&cam, EDITOR_MODE_3D));
    EditorCameraController ctrl;
    TEST_CHECK_OK(ctx, editor_camera_controller_init(&ctrl, &cam));

    EngineResult res = editor_camera_controller_mouse_down(&ctrl, CAM_CTRL_MOUSE_RIGHT, TEST_CAM_CTRL_DRAG_START_X, TEST_CAM_CTRL_DRAG_START_Y, false);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_camera_controller_is_navigating(&ctrl));
    TEST_CHECK_TRUE(ctx, ctrl.nav_state == CAM_NAV_STATE_ORBIT);

    float initial_yaw = cam.yaw;
    res = editor_camera_controller_mouse_move(&ctrl, TEST_CAM_CTRL_DRAG_END_X, TEST_CAM_CTRL_DRAG_END_Y);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, cam.yaw != initial_yaw);

    res = editor_camera_controller_mouse_up(&ctrl, CAM_CTRL_MOUSE_RIGHT);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_camera_controller_is_navigating(&ctrl));
    TEST_CHECK_TRUE(ctx, ctrl.nav_state == CAM_NAV_STATE_IDLE);
}

static void test_cam_ctrl_pan_navigation(TestCaseContext *ctx)
{
    EditorCamera cam;
    TEST_CHECK_OK(ctx, editor_camera_init(&cam, EDITOR_MODE_3D));
    EditorCameraController ctrl;
    TEST_CHECK_OK(ctx, editor_camera_controller_init(&ctrl, &cam));

    EngineResult res = editor_camera_controller_mouse_down(&ctrl, CAM_CTRL_MOUSE_MIDDLE, TEST_CAM_CTRL_DRAG_START_X, TEST_CAM_CTRL_DRAG_START_Y, false);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ctrl.nav_state == CAM_NAV_STATE_PAN);

    Vec3 init_target = cam.target;
    res = editor_camera_controller_mouse_move(&ctrl, TEST_CAM_CTRL_DRAG_END_X, TEST_CAM_CTRL_DRAG_END_Y);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, cam.target.x != init_target.x || cam.target.y != init_target.y);

    res = editor_camera_controller_mouse_up(&ctrl, CAM_CTRL_MOUSE_MIDDLE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_camera_controller_is_navigating(&ctrl));
}

static void test_cam_ctrl_zoom_focus_reset(TestCaseContext *ctx)
{
    EditorCamera cam;
    TEST_CHECK_OK(ctx, editor_camera_init(&cam, EDITOR_MODE_3D));
    EditorCameraController ctrl;
    TEST_CHECK_OK(ctx, editor_camera_controller_init(&ctrl, &cam));

    float init_dist = cam.distance;
    TEST_CHECK_OK(ctx, editor_camera_controller_scroll(&ctrl, TEST_CAM_CTRL_SCROLL_DELTA));
    TEST_CHECK_TRUE(ctx, cam.distance < init_dist);

    Vec3 target = { TEST_CAM_CTRL_TARGET_POS_X, TEST_CAM_CTRL_TARGET_POS_Y, TEST_CAM_CTRL_TARGET_POS_Z };
    TEST_CHECK_OK(ctx, editor_camera_controller_focus(&ctrl, target));
    TEST_CHECK_TRUE(ctx, cam.target.x == TEST_CAM_CTRL_TARGET_POS_X);

    TEST_CHECK_OK(ctx, editor_camera_controller_reset(&ctrl));
    TEST_CHECK_TRUE(ctx, cam.target.x == 0.0f);
    TEST_CHECK_TRUE(ctx, cam.distance == CAM_CTRL_DEFAULT_DIST);

    TEST_CHECK_OK(ctx, editor_camera_controller_toggle_mode(&ctrl));
    TEST_CHECK_TRUE(ctx, cam.mode == EDITOR_MODE_2D);
}

static void test_cam_ctrl_invalid_arguments(TestCaseContext *ctx)
{
    EditorCamera cam;
    TEST_CHECK_OK(ctx, editor_camera_init(&cam, EDITOR_MODE_3D));
    EditorCameraController ctrl;
    TEST_CHECK_OK(ctx, editor_camera_controller_init(&ctrl, &cam));

    Vec3 target = { 0.0f, 0.0f, 0.0f };
    TEST_CHECK_RESULT(ctx, editor_camera_controller_init(NULL, &cam), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_init(&ctrl, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_mouse_down(NULL, 1, 0.0f, 0.0f, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_mouse_up(NULL, 1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_mouse_move(NULL, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_scroll(NULL, 1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_focus(NULL, target), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_controller_toggle_mode(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_camera_controller_is_navigating(NULL));
}

static const TestCaseDesc CAM_CTRL_TEST_CASES[] = {
    { TEST_CASE_CAM_CTRL_INIT, test_cam_ctrl_init_state },
    { TEST_CASE_CAM_CTRL_ORBIT, test_cam_ctrl_orbit_navigation },
    { TEST_CASE_CAM_CTRL_PAN, test_cam_ctrl_pan_navigation },
    { TEST_CASE_CAM_CTRL_ZOOM_RESET, test_cam_ctrl_zoom_focus_reset },
    { TEST_CASE_CAM_CTRL_INVALID, test_cam_ctrl_invalid_arguments }
};

void test_editor_camera_controller_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_CAM_CTRL_SUITE_NAME,
        .cases = CAM_CTRL_TEST_CASES,
        .case_count = (size_t)(sizeof(CAM_CTRL_TEST_CASES) / sizeof(CAM_CTRL_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
