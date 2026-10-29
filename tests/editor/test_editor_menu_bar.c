#include "editor/test_editor_menu_bar.h"
#include <string.h>
#include "editor/editor_menu_bar.h"
#include "editor/test_editor_menu_bar_defs.h"
#include "framework/test_assertions.h"

static void test_menu_bar_init_and_structure(TestCaseContext *ctx)
{
    EditorMenuBar bar;
    EngineResult res = editor_menu_bar_init(&bar);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, editor_menu_bar_get_menu_count(&bar), EDITOR_MENU_MAX_MENUS);

    const EditorMenuDropdown *file_menu = editor_menu_bar_get_menu(&bar, MENU_IDX_FILE);
    TEST_CHECK_NOT_NULL(ctx, file_menu);
    TEST_CHECK_CSTR_EQ(ctx, file_menu->title, MENU_TITLE_FILE);
    TEST_CHECK_TRUE(ctx, file_menu->item_count > EDITOR_MENU_ZERO_SZ);

    const EditorMenuDropdown *edit_menu = editor_menu_bar_get_menu(&bar, MENU_IDX_EDIT);
    TEST_CHECK_NOT_NULL(ctx, edit_menu);
    TEST_CHECK_CSTR_EQ(ctx, edit_menu->title, MENU_TITLE_EDIT);

    const EditorMenuDropdown *ent_menu = editor_menu_bar_get_menu(&bar, MENU_IDX_ENTITY);
    TEST_CHECK_NOT_NULL(ctx, ent_menu);
    TEST_CHECK_CSTR_EQ(ctx, ent_menu->title, MENU_TITLE_ENTITY);

    const EditorMenuDropdown *view_menu = editor_menu_bar_get_menu(&bar, MENU_IDX_VIEW);
    TEST_CHECK_NOT_NULL(ctx, view_menu);
    TEST_CHECK_CSTR_EQ(ctx, view_menu->title, MENU_TITLE_VIEW);
}

static void test_menu_bar_toggle_and_close(TestCaseContext *ctx)
{
    EditorMenuBar bar;
    TEST_CHECK_OK(ctx, editor_menu_bar_init(&bar));

    EngineResult res = editor_menu_bar_toggle_menu(&bar, MENU_IDX_FILE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, bar.menus[MENU_IDX_FILE].is_open);
    TEST_CHECK_FALSE(ctx, bar.menus[MENU_IDX_EDIT].is_open);

    res = editor_menu_bar_toggle_menu(&bar, MENU_IDX_EDIT);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, bar.menus[MENU_IDX_FILE].is_open);
    TEST_CHECK_TRUE(ctx, bar.menus[MENU_IDX_EDIT].is_open);

    res = editor_menu_bar_close_all(&bar);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, bar.menus[MENU_IDX_EDIT].is_open);
    TEST_CHECK_TRUE(ctx, bar.active_menu_index == EDITOR_MENU_NO_ACTIVE);
}

static void test_menu_bar_trigger_actions(TestCaseContext *ctx)
{
    EditorMenuBar bar;
    TEST_CHECK_OK(ctx, editor_menu_bar_init(&bar));
    TEST_CHECK_OK(ctx, editor_menu_bar_toggle_menu(&bar, MENU_IDX_FILE));

    uint32_t triggered = (uint32_t)MENU_ACTION_NONE;
    EngineResult res = editor_menu_bar_trigger_action(&bar, (uint32_t)MENU_ACTION_FILE_SAVE, &triggered);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, triggered, (uint32_t)MENU_ACTION_FILE_SAVE);
    TEST_CHECK_FALSE(ctx, bar.menus[MENU_IDX_FILE].is_open);
}

static void test_menu_bar_invalid_arguments(TestCaseContext *ctx)
{
    EditorMenuBar bar;
    TEST_CHECK_OK(ctx, editor_menu_bar_init(&bar));

    uint32_t act = (uint32_t)MENU_ACTION_NONE;
    TEST_CHECK_RESULT(ctx, editor_menu_bar_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_SIZE_EQ(ctx, editor_menu_bar_get_menu_count(NULL), EDITOR_MENU_ZERO_SZ);
    TEST_CHECK_NULL(ctx, editor_menu_bar_get_menu(NULL, MENU_IDX_FILE));
    TEST_CHECK_NULL(ctx, editor_menu_bar_get_menu(&bar, TEST_MENU_BAR_OOB_INDEX));
    TEST_CHECK_RESULT(ctx, editor_menu_bar_toggle_menu(NULL, MENU_IDX_FILE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_menu_bar_toggle_menu(&bar, TEST_MENU_BAR_OOB_INDEX), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_menu_bar_close_all(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_menu_bar_trigger_action(NULL, (uint32_t)MENU_ACTION_FILE_NEW, &act), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_menu_bar_trigger_action(&bar, (uint32_t)MENU_ACTION_FILE_NEW, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc MENU_BAR_TEST_CASES[] = {
    { TEST_CASE_MENU_BAR_INIT, test_menu_bar_init_and_structure },
    { TEST_CASE_MENU_BAR_TOGGLE, test_menu_bar_toggle_and_close },
    { TEST_CASE_MENU_BAR_TRIGGER, test_menu_bar_trigger_actions },
    { TEST_CASE_MENU_BAR_INVALID, test_menu_bar_invalid_arguments }
};

void test_editor_menu_bar_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_MENU_BAR_SUITE_NAME,
        .cases = MENU_BAR_TEST_CASES,
        .case_count = (size_t)(sizeof(MENU_BAR_TEST_CASES) / sizeof(MENU_BAR_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
