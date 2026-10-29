#include "editor/test_editor_overlay.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_overlay.h"
#include "editor/test_editor_overlay_defs.h"
#include "framework/test_assertions.h"
#include "platform/platform_defs.h"

static void test_editor_overlay_lifecycle_and_toggle(TestCaseContext *ctx)
{
    EditorOverlay *overlay = NULL;
    TEST_CHECK_OK(ctx, editor_overlay_create(ctx->allocator, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT, &overlay));
    TEST_CHECK_NOT_NULL(ctx, overlay);
    TEST_CHECK_FALSE(ctx, editor_overlay_is_active(overlay));

    editor_overlay_set_active(overlay, true);
    TEST_CHECK_TRUE(ctx, editor_overlay_is_active(overlay));

    editor_overlay_toggle(overlay);
    TEST_CHECK_FALSE(ctx, editor_overlay_is_active(overlay));

    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_context(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_menu_bar(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_drag_drop(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_camera(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_camera_controller(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_build(overlay));
    TEST_CHECK_NULL(ctx, editor_overlay_get_menu_bar(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_drag_drop(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_camera(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_camera_controller(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_build(NULL));
    TEST_CHECK_OK(ctx, editor_overlay_destroy(overlay));
}

static void test_editor_overlay_keys_and_modes(TestCaseContext *ctx)
{
    EditorOverlay *overlay = NULL;
    TEST_CHECK_OK(ctx, editor_overlay_create(ctx->allocator, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT, &overlay));

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_F1));
    TEST_CHECK_TRUE(ctx, editor_overlay_is_active(overlay));

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_TAB));
    TEST_CHECK_FALSE(ctx, editor_overlay_is_active(overlay));

    editor_overlay_set_active(overlay, true);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_F2));
    EditorContext *ec = editor_overlay_get_context(overlay);
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->mode == EDITOR_MODE_2D);

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->is_playing);

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_1));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->tool == EDITOR_TOOL_SELECT);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_2));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->tool == EDITOR_TOOL_TRANSLATE);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_3));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->tool == EDITOR_TOOL_ROTATE);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_4));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->tool == EDITOR_TOOL_SCALE);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_DOWN));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->has_selection);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_UP));
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->has_selection);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_DELETE));
    TEST_CHECK_FALSE(ctx, ec->has_selection);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_key_down(overlay, PLATFORM_SCANCODE_S));
    TEST_CHECK_FALSE(ctx, ec->is_scene_dirty);

    editor_overlay_handle_mouse_motion(overlay, TEST_OVERLAY_MOUSE_X, TEST_OVERLAY_MOUSE_Y);
    TEST_CHECK_TRUE(ctx, ec != NULL && ec->mouse_x == TEST_OVERLAY_MOUSE_X);
    TEST_CHECK_TRUE(ctx, editor_overlay_handle_mouse_button(overlay, (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT, true, TEST_OVERLAY_BTN_MODE_X, TEST_OVERLAY_BTN_MODE_Y));
    TEST_CHECK_FALSE(ctx, editor_overlay_handle_mouse_button(NULL, (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT, true, TEST_OVERLAY_ZERO_F32, TEST_OVERLAY_ZERO_F32));

    TEST_CHECK_OK(ctx, editor_overlay_destroy(overlay));
}

static void test_editor_overlay_render(TestCaseContext *ctx)
{
    EditorOverlay *overlay = NULL;
    TEST_CHECK_OK(ctx, editor_overlay_create(ctx->allocator, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT, &overlay));

    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_OVERLAY_PIXELS * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));

    TEST_CHECK_OK(ctx, editor_overlay_render(overlay, pixels, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT));

    editor_overlay_set_active(overlay, true);
    TEST_CHECK_OK(ctx, editor_overlay_render(overlay, pixels, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT));

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
    TEST_CHECK_OK(ctx, editor_overlay_destroy(overlay));
}

static void test_editor_overlay_invalid_arguments(TestCaseContext *ctx)
{
    EditorOverlay *overlay = NULL;
    TEST_CHECK_RESULT(ctx, editor_overlay_create(NULL, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT, &overlay), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_overlay_create(ctx->allocator, TEST_OVERLAY_ZERO_U32, TEST_OVERLAY_HEIGHT, &overlay), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_overlay_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_overlay_is_active(NULL));
    editor_overlay_set_active(NULL, true);
    editor_overlay_toggle(NULL);
    TEST_CHECK_FALSE(ctx, editor_overlay_handle_key_down(NULL, PLATFORM_SCANCODE_F1));
    TEST_CHECK_RESULT(ctx, editor_overlay_render(NULL, NULL, TEST_OVERLAY_ZERO_U32, TEST_OVERLAY_ZERO_U32), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, editor_overlay_get_context(NULL));
}

static void test_editor_overlay_unity_features(TestCaseContext *ctx)
{
    EditorOverlay *overlay = NULL;
    TEST_CHECK_OK(ctx, editor_overlay_create(ctx->allocator, TEST_OVERLAY_WIDTH, TEST_OVERLAY_HEIGHT, &overlay));

    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_context_menu(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_asset_browser(overlay));
    TEST_CHECK_NOT_NULL(ctx, editor_overlay_get_attribute_editor(overlay));
    TEST_CHECK_TRUE(ctx, editor_overlay_get_layout_preset(overlay) == EDITOR_LAYOUT_2_BY_3);

    editor_overlay_set_layout_preset(overlay, EDITOR_LAYOUT_DEFAULT);
    TEST_CHECK_TRUE(ctx, editor_overlay_get_layout_preset(overlay) == EDITOR_LAYOUT_DEFAULT);

    editor_overlay_set_active(overlay, true);

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_mouse_button(overlay, (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT, true, TEST_OVERLAY_BTN_LAYOUT_X, TEST_OVERLAY_BTN_MODE_Y));
    TEST_CHECK_TRUE(ctx, editor_overlay_get_layout_preset(overlay) != EDITOR_LAYOUT_DEFAULT);

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_mouse_button(overlay, (uint32_t)PLATFORM_MOUSE_BUTTON_RIGHT, true, TEST_OVERLAY_MOUSE_X, TEST_OVERLAY_ASSET_CLICK_Y));
    EditorContextMenu *menu = editor_overlay_get_context_menu(overlay);
    TEST_CHECK_TRUE(ctx, editor_context_menu_is_open(menu));

    TEST_CHECK_TRUE(ctx, editor_overlay_handle_mouse_button(overlay, (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT, true, TEST_OVERLAY_MOUSE_X, TEST_OVERLAY_ASSET_CLICK_Y));
    TEST_CHECK_FALSE(ctx, editor_context_menu_is_open(menu));

    TEST_CHECK_NULL(ctx, editor_overlay_get_context_menu(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_asset_browser(NULL));
    TEST_CHECK_NULL(ctx, editor_overlay_get_attribute_editor(NULL));
    TEST_CHECK_TRUE(ctx, editor_overlay_get_layout_preset(NULL) == EDITOR_LAYOUT_2_BY_3);
    editor_overlay_set_layout_preset(NULL, EDITOR_LAYOUT_WIDE);

    TEST_CHECK_OK(ctx, editor_overlay_destroy(overlay));
}

static const TestCaseDesc OVERLAY_TEST_CASES[] = {
    { TEST_CASE_EDITOR_OVERLAY_LIFECYCLE, test_editor_overlay_lifecycle_and_toggle },
    { TEST_CASE_EDITOR_OVERLAY_KEYS, test_editor_overlay_keys_and_modes },
    { TEST_CASE_EDITOR_OVERLAY_RENDER, test_editor_overlay_render },
    { TEST_CASE_EDITOR_OVERLAY_INVALID, test_editor_overlay_invalid_arguments },
    { TEST_CASE_EDITOR_OVERLAY_UNITY, test_editor_overlay_unity_features }
};

void test_editor_overlay_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_OVERLAY_SUITE_NAME;
    suite.cases = OVERLAY_TEST_CASES;
    suite.case_count = sizeof(OVERLAY_TEST_CASES) / sizeof(OVERLAY_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
