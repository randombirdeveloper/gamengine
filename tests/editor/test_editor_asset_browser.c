#include "editor/test_editor_asset_browser.h"
#include <string.h>
#include "editor/editor_asset_browser.h"
#include "editor/test_editor_asset_browser_defs.h"
#include "framework/test_assertions.h"

static void test_browser_init_and_items(TestCaseContext *ctx)
{
    EditorAssetBrowser b;
    EngineResult res = editor_asset_browser_init(&b);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(&b), DIR_ROOT_PATH);
    TEST_CHECK_TRUE(ctx, editor_asset_browser_get_count(&b) > ASSET_BROWSER_ZERO_SZ);

    const AssetBrowserItem *it0 = editor_asset_browser_get_item(&b, ASSET_BROWSER_ZERO_SZ);
    TEST_CHECK_NOT_NULL(ctx, it0);
    TEST_CHECK_CSTR_EQ(ctx, it0->name, DIR_NAME_SCRIPTS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)it0->type, (uint32_t)ASSET_ITEM_DIR);

    const AssetBrowserItem *oob = editor_asset_browser_get_item(&b, TEST_BROWSER_OOB_INDEX);
    TEST_CHECK_NULL(ctx, oob);
}

static void test_browser_navigation(TestCaseContext *ctx)
{
    EditorAssetBrowser b;
    TEST_CHECK_OK(ctx, editor_asset_browser_init(&b));

    EngineResult res = editor_asset_browser_navigate(&b, DIR_NAME_SCRIPTS);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(&b), DIR_SCRIPTS_PATH);

    res = editor_asset_browser_navigate(&b, DIR_NAME_MOVEMENTS);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(&b), DIR_MOVEMENTS_PATH);

    const AssetBrowserItem *mov_item = editor_asset_browser_get_item(&b, ASSET_BROWSER_ZERO_SZ);
    TEST_CHECK_NOT_NULL(ctx, mov_item);
    TEST_CHECK_CSTR_EQ(ctx, mov_item->name, FILE_NAME_PLAYER_MOV);

    res = editor_asset_browser_navigate_up(&b);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(&b), DIR_SCRIPTS_PATH);

    res = editor_asset_browser_navigate_up(&b);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(&b), DIR_ROOT_PATH);
}

static void test_browser_add_file(TestCaseContext *ctx)
{
    EditorAssetBrowser b;
    TEST_CHECK_OK(ctx, editor_asset_browser_init(&b));
    size_t initial = editor_asset_browser_get_count(&b);

    EngineResult res = editor_asset_browser_add_file(&b, TEST_BROWSER_FILE_NAME, ASSET_ITEM_SCRIPT, TEST_BROWSER_FILE_SIZE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, editor_asset_browser_get_count(&b), initial + ASSET_BROWSER_ONE_SZ);

    const AssetBrowserItem *added = editor_asset_browser_get_item(&b, initial);
    TEST_CHECK_NOT_NULL(ctx, added);
    TEST_CHECK_CSTR_EQ(ctx, added->name, TEST_BROWSER_FILE_NAME);
    TEST_CHECK_SIZE_EQ(ctx, added->size_bytes, TEST_BROWSER_FILE_SIZE);
}

static void test_browser_invalid_arguments(TestCaseContext *ctx)
{
    EditorAssetBrowser b;
    TEST_CHECK_OK(ctx, editor_asset_browser_init(&b));

    TEST_CHECK_RESULT(ctx, editor_asset_browser_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_navigate(NULL, DIR_NAME_SCRIPTS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_navigate(&b, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_navigate(&b, TEST_BROWSER_UNKNOWN_DIR), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_navigate_up(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_add_file(NULL, TEST_BROWSER_FILE_NAME, ASSET_ITEM_SCRIPT, TEST_BROWSER_FILE_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_asset_browser_add_file(&b, NULL, ASSET_ITEM_SCRIPT, TEST_BROWSER_FILE_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_SIZE_EQ(ctx, editor_asset_browser_get_count(NULL), ASSET_BROWSER_ZERO_SZ);
    TEST_CHECK_NULL(ctx, editor_asset_browser_get_item(NULL, ASSET_BROWSER_ZERO_SZ));
    TEST_CHECK_CSTR_EQ(ctx, editor_asset_browser_get_path(NULL), DIR_ROOT_PATH);
}

static const TestCaseDesc BROWSER_TEST_CASES[] = {
    { TEST_CASE_BROWSER_INIT, test_browser_init_and_items },
    { TEST_CASE_BROWSER_NAV, test_browser_navigation },
    { TEST_CASE_BROWSER_ADD, test_browser_add_file },
    { TEST_CASE_BROWSER_INVALID, test_browser_invalid_arguments }
};

void test_editor_asset_browser_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_ASSET_BROWSER_SUITE_NAME,
        .cases = BROWSER_TEST_CASES,
        .case_count = (size_t)(sizeof(BROWSER_TEST_CASES) / sizeof(BROWSER_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
