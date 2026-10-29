#include "editor/test_editor_panel_assets.h"
#include <string.h>
#include "editor/editor_panel_assets.h"
#include "editor/test_editor_panel_assets_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

static void test_editor_panel_assets_init_and_items(TestCaseContext *ctx)
{
    EditorPanelAssets panel;
    TEST_CHECK_OK(ctx, editor_panel_assets_init(&panel, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, panel.item_count, EDITOR_U32_ZERO);
    TEST_CHECK_FALSE(ctx, panel.has_selection);

    TEST_CHECK_OK(ctx, editor_panel_assets_add_item(&panel, TEST_ASSET_NAME_HERO, TEST_ASSET_PATH_HERO, EDITOR_ASSET_TYPE_TEXTURE, TEST_ASSET_SIZE_HERO));
    TEST_CHECK_U32_EQ(ctx, panel.item_count, EDITOR_U32_ONE);

    const EditorAssetItem *item = NULL;
    TEST_CHECK_OK(ctx, editor_panel_assets_get_item(&panel, EDITOR_U32_ZERO, &item));
    TEST_CHECK_TRUE(ctx, item != NULL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)item->type, (uint32_t)EDITOR_ASSET_TYPE_TEXTURE);

    TEST_CHECK_OK(ctx, editor_panel_assets_clear_items(&panel));
    TEST_CHECK_U32_EQ(ctx, panel.item_count, EDITOR_U32_ZERO);

    TEST_CHECK_OK(ctx, editor_panel_assets_cleanup(&panel));
}

static void test_editor_panel_assets_directory_and_selection(TestCaseContext *ctx)
{
    EditorPanelAssets panel;
    TEST_CHECK_OK(ctx, editor_panel_assets_init(&panel, ctx->allocator));

    TEST_CHECK_OK(ctx, editor_panel_assets_set_directory(&panel, TEST_ASSET_DIR_TEXTURES));
    TEST_CHECK_FALSE(ctx, panel.has_selection);

    TEST_CHECK_OK(ctx, editor_panel_assets_add_item(&panel, TEST_ASSET_NAME_HERO, TEST_ASSET_PATH_HERO, EDITOR_ASSET_TYPE_TEXTURE, TEST_ASSET_SIZE_HERO));
    TEST_CHECK_OK(ctx, editor_panel_assets_select(&panel, EDITOR_U32_ZERO));
    TEST_CHECK_TRUE(ctx, panel.has_selection);
    TEST_CHECK_U32_EQ(ctx, panel.selected_idx, EDITOR_U32_ZERO);

    TEST_CHECK_OK(ctx, editor_panel_assets_clear_selection(&panel));
    TEST_CHECK_FALSE(ctx, panel.has_selection);

    TEST_CHECK_OK(ctx, editor_panel_assets_cleanup(&panel));
}

static void test_editor_panel_assets_filter(TestCaseContext *ctx)
{
    EditorPanelAssets panel;
    TEST_CHECK_OK(ctx, editor_panel_assets_init(&panel, ctx->allocator));

    TEST_CHECK_OK(ctx, editor_panel_assets_set_filter(&panel, ".png"));
    TEST_CHECK_TRUE(ctx, panel.filter_buffer[EDITOR_U32_ZERO] == '.');

    TEST_CHECK_OK(ctx, editor_panel_assets_cleanup(&panel));
}

static void test_editor_panel_assets_invalid_arguments(TestCaseContext *ctx)
{
    EditorPanelAssets panel;
    TEST_CHECK_OK(ctx, editor_panel_assets_init(&panel, ctx->allocator));

    TEST_CHECK_RESULT(ctx, editor_panel_assets_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_init(&panel, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_panel_assets_add_item(NULL, "a", "p", EDITOR_ASSET_TYPE_OTHER, (size_t)EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_add_item(&panel, NULL, "p", EDITOR_ASSET_TYPE_OTHER, (size_t)EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_add_item(&panel, "a", NULL, EDITOR_ASSET_TYPE_OTHER, (size_t)EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_panel_assets_clear_items(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_set_directory(NULL, "dir"), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_select(NULL, EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_select(&panel, EDITOR_ASSETS_MAX_ITEMS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_panel_assets_clear_selection(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_set_filter(NULL, "f"), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_assets_get_item(NULL, EDITOR_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_panel_assets_cleanup(&panel));
}

static const TestCaseDesc k_assets_cases[] = {
    {TEST_CASE_ASSETS_INIT, test_editor_panel_assets_init_and_items},
    {TEST_CASE_ASSETS_DIR, test_editor_panel_assets_directory_and_selection},
    {TEST_CASE_ASSETS_FILTER, test_editor_panel_assets_filter},
    {TEST_CASE_ASSETS_INVALID, test_editor_panel_assets_invalid_arguments}
};

void test_editor_panel_assets_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_ASSETS_SUITE_NAME;
    suite.cases = k_assets_cases;
    suite.case_count = sizeof(k_assets_cases) / sizeof(k_assets_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
