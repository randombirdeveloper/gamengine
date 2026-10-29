#include "editor/test_editor_camera_preview.h"
#include <string.h>
#include "containers/handle.h"
#include "core/core_defs.h"
#include "editor/editor_camera_preview.h"
#include "editor/test_editor_camera_preview_defs.h"
#include "framework/test_assertions.h"

static void test_cam_preview_init_and_state(TestCaseContext *ctx)
{
    EditorCameraPreview preview;
    EngineResult res = editor_camera_preview_init(&preview);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_camera_preview_is_active(&preview));

    Handle h = resource_handle_make(TEST_CAM_SLOT, TEST_CAM_GEN, TEST_CAM_TYPE);
    res = editor_camera_preview_set_active_camera(
        &preview, h, TEST_CAM_FOV, TEST_CAM_ASPECT, TEST_CAM_NEAR, TEST_CAM_FAR);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_camera_preview_is_active(&preview));

    res = editor_camera_preview_clear(&preview);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_camera_preview_is_active(&preview));
}

static void test_cam_preview_bounds_and_render(TestCaseContext *ctx)
{
    EditorCameraPreview preview;
    TEST_CHECK_OK(ctx, editor_camera_preview_init(&preview));

    Handle h = resource_handle_make(TEST_CAM_SLOT, TEST_CAM_GEN, TEST_CAM_TYPE);
    TEST_CHECK_OK(ctx, editor_camera_preview_set_active_camera(
        &preview, h, TEST_CAM_FOV, TEST_CAM_ASPECT, TEST_CAM_NEAR, TEST_CAM_FAR));

    UiRect bounds = {0};
    EngineResult res = editor_camera_preview_compute_bounds(
        &preview, TEST_VP_X, TEST_VP_Y, TEST_VP_W, TEST_VP_H, &bounds);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, bounds.width == CAM_PREVIEW_WIDTH);
    TEST_CHECK_TRUE(ctx, bounds.height == CAM_PREVIEW_HEIGHT);

    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_CAM_FB_PIXELS * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));

    res = editor_camera_preview_render(&preview, pixels, TEST_CAM_FB_W, TEST_CAM_FB_H, &bounds);
    TEST_CHECK_OK(ctx, res);

    bool has_pixels = false;
    for (size_t i = 0; i < TEST_CAM_FB_PIXELS; ++i) {
        if (pixels[i] != 0U) {
            has_pixels = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixels);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
}

static void test_cam_preview_invalid_arguments(TestCaseContext *ctx)
{
    EditorCameraPreview preview;
    TEST_CHECK_OK(ctx, editor_camera_preview_init(&preview));

    UiRect bounds = {0};
    Handle invalid_h = {0};

    TEST_CHECK_RESULT(ctx, editor_camera_preview_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_preview_set_active_camera(NULL, invalid_h, 0, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_preview_set_active_camera(&preview, invalid_h, 0, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_preview_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_camera_preview_is_active(NULL));

    TEST_CHECK_RESULT(ctx, editor_camera_preview_compute_bounds(NULL, 0, 0, 0, 0, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_preview_compute_bounds(&preview, 0, 0, 0, 0, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_camera_preview_compute_bounds(&preview, 0, 0, 10.0f, 10.0f, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_camera_preview_render(NULL, NULL, 0, 0, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CAM_PREVIEW_TEST_CASES[] = {
    { TEST_CASE_CAM_PREVIEW_INIT, test_cam_preview_init_and_state },
    { TEST_CASE_CAM_PREVIEW_BOUNDS, test_cam_preview_bounds_and_render },
    { TEST_CASE_CAM_PREVIEW_INVALID, test_cam_preview_invalid_arguments }
};

void test_editor_camera_preview_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CAM_PREVIEW_SUITE_NAME;
    suite.cases = CAM_PREVIEW_TEST_CASES;
    suite.case_count = sizeof(CAM_PREVIEW_TEST_CASES) / sizeof(CAM_PREVIEW_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
