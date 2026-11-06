#include "game/test_fps_ui_settings_view_draw.h"
#include "core/core_defs.h"
#include "core/engine_bootstrap.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_settings_view.h"
#include "game/fps_ui_renderer.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "game/fps_ui_settings_view_draw.h"
#include "game/test_fps_ui_settings_view_draw_defs.h"

static void test_draw_build_all_tabs(TestCaseContext *ctx)
{
    FpsUiSettingsView view = {0};
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, TEST_DRAW_VIEW_W, TEST_DRAW_VIEW_H));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));

    RhiTextureHandle white = { .slot_index = U32_ONE, .generation = U32_ONE };
    FpsUiMenuDrawContext mctx = {
        .white_texture = white,
        .font_texture_regular = white,
        .font_regular = NULL,
        .texts = NULL,
        .action_map = NULL,
        .i18n = NULL
    };

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(NULL, &tree, &mctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(&view, NULL, &mctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(&view, &tree, NULL)));

    for (uint32_t t = U32_ZERO; t < FPS_SETTINGS_TAB_COUNT; t += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, (FpsSettingsTab)t));
        TEST_CHECK_OK(ctx, fps_ui_settings_view_draw_build_widgets(&view, &tree, &mctx));
        TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);
    }

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

static void test_localized_footer(TestCaseContext *ctx)
{
    EngineBootstrap bootstrap = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, engine_bootstrap_init(&bootstrap, ctx->allocator, false));
    uint8_t *bytes = NULL;
    size_t byte_count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&bootstrap.vfs, string_view_from_cstr(TEST_DRAW_FONT_URI), ctx->allocator, &bytes, &byte_count));
    AssetFontAtlas *font = NULL;
    TEST_CHECK_OK(ctx, loader_font_atlas_load(ctx->allocator, bytes, byte_count, (void **)&font));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, bytes, byte_count));
    UiWidgetTree tree = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, bootstrap.i18n));
    FpsUiSettingsView view = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, FPS_SETTINGS_CARD_W, FPS_SETTINGS_CARD_H));
    FpsUiMenuDrawContext context = {.font_regular = font, .i18n = bootstrap.i18n};
    static const char *const locales[] = {TEST_DRAW_TURKISH, TEST_DRAW_ENGLISH};
    static const char *const tabs[] = {TEST_DRAW_TAB_TR, TEST_DRAW_TAB_EN};
    static const char *const apply_labels[] = {TEST_DRAW_APPLY_TR, TEST_DRAW_APPLY_EN};
    for (size_t locale = INDEX_FIRST; locale < sizeof(locales) / sizeof(locales[INDEX_FIRST]); locale += INDEX_STEP) {
        TEST_CHECK_OK(ctx, i18n_set_active_locale(bootstrap.i18n, string_view_from_cstr(locales[locale])));
        for (uint32_t tab = U32_ZERO; tab < FPS_SETTINGS_TAB_COUNT; tab += U32_ONE) {
            ui_widget_tree_begin_frame(&tree);
            TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, (FpsSettingsTab)tab));
            TEST_CHECK_OK(ctx, fps_ui_settings_view_draw_build_widgets(&view, &tree, &context));
            TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&tree, view.canvas_width, view.canvas_height));
            bool found_tab = false;
            bool found_apply = false;
            for (uint32_t index = U32_ZERO; index < tree.widget_count; index += U32_ONE) {
                const UiWidget *widget = &tree.widgets[index];
                if (widget->type != UI_WIDGET_TYPE_TEXT) { continue; }
                if (strcmp(widget->direct_text, tabs[locale]) == I32_ZERO) { found_tab = true; }
                if (strcmp(widget->direct_text, apply_labels[locale]) == I32_ZERO) {
                    found_apply = true;
                    TEST_CHECK_TRUE(ctx, widget->shaped.quad_count > U32_ZERO);
                    TEST_CHECK_TRUE(ctx, widget->computed_rect.y >= view.apply_btn_rect.y);
                    TEST_CHECK_TRUE(ctx, widget->shaped.bounds_width * widget->text_scale <= view.apply_btn_rect.width);
                }
            }
            TEST_CHECK_TRUE(ctx, found_tab);
            TEST_CHECK_TRUE(ctx, found_apply);
        }
    }
    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    MockRhiDevice mock = CORE_ZERO_INIT;
    RhiDevice device = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock, ctx->allocator));
    mock_rhi_device_get_rhi_device(&mock, &device);
    FpsUiRenderer renderer = CORE_ZERO_INIT;
    FpsUiRendererDesc descriptor = {.font_regular = font, .font_bold = font,
        .canvas_width = FPS_SETTINGS_CARD_W, .canvas_height = FPS_SETTINGS_CARD_H, .i18n = bootstrap.i18n};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&renderer, ctx->allocator, &device, &descriptor));
    FpsRenderSnapshot snapshot = CORE_ZERO_INIT;
    FpsHudModel model = CORE_ZERO_INIT;
    snapshot.is_paused = true;
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&renderer.menu, FPS_MENU_SCREEN_SHOP));
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&renderer, &snapshot, &model, FLOAT_ZERO));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)renderer.menu.active_screen, (uint32_t)FPS_MENU_SCREEN_SHOP);
    TEST_CHECK_U32_EQ(ctx, renderer.menu_widget_start_index, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&renderer.menu, FPS_MENU_SCREEN_SETTINGS));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&renderer.menu.settings_view, FPS_SETTINGS_TAB_CONTROLS));
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&renderer, &snapshot, &model, FLOAT_ZERO));
    TEST_CHECK_U32_EQ(ctx, renderer.menu_widget_start_index, U32_ZERO);
    bool save_visible = false;
    for (uint32_t index = U32_ZERO; index < renderer.tree.widget_count; index += U32_ONE) {
        const UiWidget *widget = &renderer.tree.widgets[index];
        if (widget->type == UI_WIDGET_TYPE_TEXT && strcmp(widget->direct_text, TEST_DRAW_APPLY_EN) == I32_ZERO) {
            save_visible = widget->shaped.quad_count > U32_ZERO;
        }
    }
    TEST_CHECK_TRUE(ctx, save_visible);
    TEST_CHECK_OK(ctx, fps_ui_renderer_resize(&renderer, TEST_DRAW_COMPACT_WIDTH, TEST_DRAW_COMPACT_HEIGHT));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&renderer.menu, FPS_MENU_SCREEN_SHOP));
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&renderer, &snapshot, &model, FLOAT_ZERO));
    bool full_price = false;
    for (uint32_t index = U32_ZERO; index < renderer.tree.widget_count; index += U32_ONE) {
        const UiWidget *widget = &renderer.tree.widgets[index];
        if (widget->type == UI_WIDGET_TYPE_TEXT && strcmp(widget->direct_text, TEST_DRAW_LONG_PRICE) == I32_ZERO) {
            full_price = true;
            TEST_CHECK_TRUE(ctx, widget->shaped.quad_count > U32_ZERO);
            TEST_CHECK_TRUE(ctx, widget->shaped.bounds_width * widget->text_scale <= widget->computed_rect.width);
        }
    }
    TEST_CHECK_TRUE(ctx, full_price);
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&renderer));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock));
    TEST_CHECK_OK(ctx, loader_font_atlas_unload(ctx->allocator, font));
    TEST_CHECK_OK(ctx, engine_bootstrap_cleanup(&bootstrap));
}

void test_fps_ui_settings_view_draw_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_SETTINGS_VIEW_DRAW_CASE_BUILD, test_draw_build_all_tabs },
        { TEST_DRAW_LOCALIZED, test_localized_footer }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_SETTINGS_VIEW_DRAW_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
