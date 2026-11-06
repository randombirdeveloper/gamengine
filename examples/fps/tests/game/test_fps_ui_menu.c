#include "game/test_fps_ui_menu.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_menu.h"
#include "game/test_fps_ui_menu_defs.h"
#include "vfs/vfs_backend_mock.h"

static void test_menu_init_and_defaults(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_TRUE(ctx, menu.is_initialized);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_NONE);
    TEST_CHECK_TRUE(ctx, menu.selected_index == FPS_MENU_INDEX_NONE);
    TEST_CHECK_TRUE(ctx, menu.hovered_index == FPS_MENU_INDEX_NONE);
    TEST_CHECK_U32_EQ(ctx, menu.prefs.version, FPS_MENU_PREFS_VERSION);
    TEST_CHECK_TRUE(ctx, strcmp(menu.prefs.locale, FPS_MENU_DEFAULT_LOCALE) == (int)FPS_MENU_U32_ZERO);
}

static void test_menu_set_screen_pause(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_PAUSE);
    TEST_CHECK_U32_EQ(ctx, menu.item_count, TEST_FPS_MENU_PAUSE_ITEMS);
    TEST_CHECK_TRUE(ctx, menu.selected_index == (int32_t)FPS_MENU_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.items[FPS_MENU_U32_ZERO].action, (uint32_t)FPS_MENU_ACTION_RESUME);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.items[FPS_MENU_U32_ONE].action, (uint32_t)FPS_MENU_ACTION_RESTART);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.items[TEST_FPS_MENU_LAST_PAUSE_INDEX].action, (uint32_t)FPS_MENU_ACTION_EXIT_GAME);
}

static void test_menu_nav_up_down(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_TRUE(ctx, menu.selected_index == (int32_t)FPS_MENU_U32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_menu_nav_down(&menu));
    TEST_CHECK_TRUE(ctx, menu.selected_index == (int32_t)FPS_MENU_U32_ONE);
    TEST_CHECK_OK(ctx, fps_ui_menu_nav_up(&menu));
    TEST_CHECK_TRUE(ctx, menu.selected_index == (int32_t)FPS_MENU_U32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_menu_nav_up(&menu));
    TEST_CHECK_TRUE(ctx, menu.selected_index == TEST_FPS_MENU_LAST_PAUSE_INDEX);
    TEST_CHECK_OK(ctx, fps_ui_menu_nav_down(&menu));
    TEST_CHECK_TRUE(ctx, menu.selected_index == (int32_t)FPS_MENU_U32_ZERO);
}

static void test_menu_activate(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_RESUME);
    TEST_CHECK_OK(ctx, fps_ui_menu_nav_down(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_RESTART);
}

static void test_menu_mouse_interaction(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_MENU_WIDTH, TEST_FPS_MENU_HEIGHT));
    UiRect r0 = menu.items[FPS_MENU_U32_ZERO].rect;
    float mx = r0.x + (r0.width * FPS_MENU_F32_HALF);
    float my = r0.y + (r0.height * FPS_MENU_F32_HALF);
    TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_move(&menu, mx, my));
    TEST_CHECK_TRUE(ctx, menu.hovered_index == (int32_t)FPS_MENU_U32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_move(&menu, TEST_FPS_MENU_OUTSIDE_X, TEST_FPS_MENU_OUTSIDE_Y));
    TEST_CHECK_TRUE(ctx, menu.hovered_index == FPS_MENU_INDEX_NONE);

    TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_down(&menu, mx, my));
    TEST_CHECK_TRUE(ctx, menu.is_mouse_pressed);
    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_up(&menu, mx, my, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_RESUME);
    TEST_CHECK_TRUE(ctx, !menu.is_mouse_pressed);
}

static void test_menu_screens_victory_gameover(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_VICTORY));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_VICTORY);
    TEST_CHECK_U32_EQ(ctx, menu.item_count, FPS_MENU_U32_TWO);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_GAME_OVER));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_GAME_OVER);
    TEST_CHECK_U32_EQ(ctx, menu.item_count, FPS_MENU_U32_TWO);
}

static void test_menu_screen_help(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_HELP));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_HELP);
    TEST_CHECK_U32_EQ(ctx, menu.item_count, FPS_MENU_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.items[FPS_MENU_U32_ZERO].action, (uint32_t)FPS_MENU_ACTION_BACK);
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_MENU_WIDTH, TEST_FPS_MENU_HEIGHT));
    TEST_CHECK_FLOAT_NEAR(ctx, menu.card_rect.width, FPS_MENU_HELP_CARD_W, TEST_FPS_MENU_EPSILON);
    TEST_CHECK_U32_EQ(ctx, FPS_MENU_CTRL_ROW_COUNT, TEST_FPS_MENU_CONTROL_COUNT);
}

static void test_menu_prefs_load_save(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_MENU_STR_USER), I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    FpsMenuPreferences prefs = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_default(&prefs));
    snprintf(prefs.locale, sizeof(prefs.locale), FPS_MENU_FMT_STR, FPS_MENU_LOCALE_TR);
    prefs.text_scale = FPS_MENU_SCALE_MID;
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_save(&prefs, &vfs, TEST_FPS_MENU_PREFS_FILE));

    FpsMenuPreferences loaded = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_load(&loaded, &vfs, TEST_FPS_MENU_PREFS_FILE, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, loaded.version, FPS_MENU_PREFS_VERSION);
    TEST_CHECK_TRUE(ctx, strcmp(loaded.locale, FPS_MENU_LOCALE_TR) == (int)FPS_MENU_U32_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, loaded.text_scale, FPS_MENU_SCALE_MID, TEST_FPS_MENU_EPSILON);

    FpsMenuPreferences fallback = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_load(
        &fallback, &vfs, TEST_FPS_MENU_MISSING_URI, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, fallback.version, FPS_MENU_PREFS_VERSION);

    const char *corrupt_data = TEST_FPS_MENU_CORRUPT_DATA;
    ByteSpan corrupt_span = { (const uint8_t *)corrupt_data, strlen(corrupt_data) };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(
        mock, string_view_from_cstr(TEST_FPS_MENU_CORRUPT_FILE), corrupt_span, U64_ZERO));
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_load(
        &fallback, &vfs, TEST_FPS_MENU_CORRUPT_URI, ctx->allocator),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_menu_widget_building(TestCaseContext *ctx)
{
    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));

    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_MENU_WIDTH, TEST_FPS_MENU_HEIGHT));

    FpsRenderSnapshot snapshot = {0};
    snapshot.is_paused = true;
    FpsUiMenuDrawContext mctx = {
        .white_texture = RHI_TEXTURE_HANDLE_INVALID,
        .font_texture_regular = RHI_TEXTURE_HANDLE_INVALID,
        .font_texture_bold = RHI_TEXTURE_HANDLE_INVALID,
        .font_regular = NULL,
        .font_bold = NULL,
        .snapshot = &snapshot
    };
    TEST_CHECK_OK(ctx, fps_ui_menu_build_widgets(&menu, &tree, &mctx));
    TEST_CHECK_TRUE(ctx, tree.widget_count > FPS_MENU_U32_ZERO);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

static void test_menu_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_ui_menu_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_set_screen(NULL, FPS_MENU_SCREEN_PAUSE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_layout(NULL, TEST_FPS_MENU_WIDTH, TEST_FPS_MENU_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_activate(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_default(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsMenuPreferences prefs = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_load(&prefs, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_menu_flow_help_settings(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_MENU_WIDTH, TEST_FPS_MENU_HEIGHT));

    menu.selected_index = TEST_FPS_MENU_HELP_INDEX;
    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_OPEN_HELP);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_SETTINGS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.settings_view.active_tab, (uint32_t)FPS_SETTINGS_TAB_CONTROLS);
    menu.settings_view.selected_row = menu.settings_view.row_count;

    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_NONE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_PAUSE);
    TEST_CHECK_U32_EQ(ctx, menu.item_count, TEST_FPS_MENU_PAUSE_ITEMS);

    menu.selected_index = TEST_FPS_MENU_SETTINGS_INDEX;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_OPEN_SETTINGS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_SETTINGS);

    TEST_CHECK_OK(ctx, fps_ui_menu_adjust_right(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_adjust_left(&menu));

    menu.settings_view.selected_row = menu.settings_view.row_count;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_PAUSE);

    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_MENU_STR_USER), I32_ZERO, vfs_backend_mock_as_backend(mock), true));
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_save(&menu.prefs, &vfs, TEST_FPS_MENU_PREFS_FILE));
    FpsUiMenu restarted = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&restarted));
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_load(&restarted.prefs, &vfs, TEST_FPS_MENU_PREFS_FILE, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, restarted.prefs.version, FPS_MENU_PREFS_VERSION);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_menu_landing_and_save_slots(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    menu.has_save = false;
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_LANDING));
    TEST_CHECK_U32_EQ(ctx, menu.item_count, TEST_FPS_MENU_LANDING_ITEMS_NO_SAVE);

    menu.has_save = true;
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_LANDING));
    TEST_CHECK_U32_EQ(ctx, menu.item_count, TEST_FPS_MENU_LANDING_ITEMS_WITH_SAVE);

    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_CONTINUE);

    menu.selected_index = (int32_t)FPS_MENU_U32_TWO;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_OPEN_LOAD_SLOTS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_SAVE_SLOTS);

    menu.selected_index = (int32_t)menu.item_count - (int32_t)FPS_MENU_U32_ONE;
    TEST_CHECK_OK(ctx, fps_ui_menu_activate(&menu, &act));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)act, (uint32_t)FPS_MENU_ACTION_BACK);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.active_screen, (uint32_t)FPS_MENU_SCREEN_LANDING);
}

static const TestCaseDesc FPS_UI_MENU_CASES[] = {
    { TEST_FPS_UI_MENU_CASE_INIT, test_menu_init_and_defaults },
    { TEST_FPS_UI_MENU_CASE_PAUSE, test_menu_set_screen_pause },
    { TEST_FPS_UI_MENU_CASE_NAV, test_menu_nav_up_down },
    { TEST_FPS_UI_MENU_CASE_ACT, test_menu_activate },
    { TEST_FPS_UI_MENU_CASE_MOUSE, test_menu_mouse_interaction },
    { TEST_FPS_UI_MENU_CASE_SCREENS, test_menu_screens_victory_gameover },
    { TEST_FPS_UI_MENU_CASE_HELP, test_menu_screen_help },
    { TEST_FPS_UI_MENU_CASE_PREFS, test_menu_prefs_load_save },
    { TEST_FPS_UI_MENU_CASE_WIDGETS, test_menu_widget_building },
    { TEST_FPS_UI_MENU_CASE_ARGS, test_menu_invalid_args },
    { TEST_FPS_UI_MENU_CASE_FLOW, test_menu_flow_help_settings },
    { TEST_FPS_UI_MENU_CASE_LANDING, test_menu_landing_and_save_slots }
};

void test_fps_ui_menu_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_MENU_SUITE,
        .cases = FPS_UI_MENU_CASES,
        .case_count = sizeof(FPS_UI_MENU_CASES) / sizeof(FPS_UI_MENU_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
