#include "game/test_fps_ui_settings_view.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_settings_view.h"
#include "game/test_fps_ui_settings_view_defs.h"
#include "vfs/vfs_backend_mock.h"

static void test_settings_view_init_and_tabs(TestCaseContext *ctx)
{
    FpsUiSettingsView view = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_init(NULL, NULL)));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view.active_tab, (uint32_t)FPS_SETTINGS_TAB_GENERAL);
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, TEST_SETTINGS_VIEW_WIDTH, TEST_SETTINGS_VIEW_HEIGHT));

    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, FPS_SETTINGS_TAB_GRAPHICS));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view.active_tab, (uint32_t)FPS_SETTINGS_TAB_GRAPHICS);

    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, FPS_SETTINGS_TAB_AUDIO));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view.active_tab, (uint32_t)FPS_SETTINGS_TAB_AUDIO);

    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, FPS_SETTINGS_TAB_CONTROLS));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view.active_tab, (uint32_t)FPS_SETTINGS_TAB_CONTROLS);
}

static void test_settings_view_nav_and_adjust(TestCaseContext *ctx)
{
    FpsUiSettingsView view = {0};
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, TEST_SETTINGS_VIEW_WIDTH, TEST_SETTINGS_VIEW_HEIGHT));

    TEST_CHECK_OK(ctx, fps_ui_settings_view_nav_down(&view));
    TEST_CHECK_U32_EQ(ctx, view.selected_row, 1U);
    TEST_CHECK_OK(ctx, fps_ui_settings_view_adjust_right(&view));
    TEST_CHECK_TRUE(ctx, view.is_dirty);

    TEST_CHECK_OK(ctx, fps_ui_settings_view_nav_up(&view));
    TEST_CHECK_U32_EQ(ctx, view.selected_row, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_settings_view_adjust_left(&view));
}

static void test_settings_view_apply_and_rebind(TestCaseContext *ctx)
{
    FpsUiSettingsView view = {0};
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, TEST_SETTINGS_VIEW_WIDTH, TEST_SETTINGS_VIEW_HEIGHT));

    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, FPS_SETTINGS_TAB_CONTROLS));
    bool is_apply = false, is_back = false;
    TEST_CHECK_OK(ctx, fps_ui_settings_view_activate(&view, &is_apply, &is_back));
    TEST_CHECK_TRUE(ctx, view.is_rebinding);

    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("user"), I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    TEST_CHECK_OK(ctx, fps_ui_settings_view_apply(&view, NULL, &vfs, NULL));
    TEST_CHECK_FALSE(ctx, view.is_dirty);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

void test_fps_ui_settings_view_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_SETTINGS_VIEW_CASE_INIT, test_settings_view_init_and_tabs },
        { TEST_FPS_UI_SETTINGS_VIEW_CASE_NAV, test_settings_view_nav_and_adjust },
        { TEST_FPS_UI_SETTINGS_VIEW_CASE_APPLY, test_settings_view_apply_and_rebind }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_SETTINGS_VIEW_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
