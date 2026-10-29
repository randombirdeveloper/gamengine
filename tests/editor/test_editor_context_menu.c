#include "editor/test_editor_context_menu.h"
#include <string.h>
#include "editor/editor_context_menu.h"
#include "editor/test_editor_context_menu_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"

static void test_context_menu_init_and_open(TestCaseContext *ctx)
{
    EditorContextMenu m;
    EngineResult res = editor_context_menu_init(&m);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_context_menu_is_open(&m));
    TEST_CHECK_TRUE(ctx, m.item_count > CONTEXT_MENU_ZERO_SZ);

    res = editor_context_menu_open(&m, TEST_CONTEXT_MOUSE_X, TEST_CONTEXT_MOUSE_Y);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_context_menu_is_open(&m));
    TEST_CHECK_FLOAT_NEAR(ctx, m.spawn_x, TEST_CONTEXT_MOUSE_X, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, m.spawn_y, TEST_CONTEXT_MOUSE_Y, MATH_EPSILON_F32);

    res = editor_context_menu_close(&m);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_context_menu_is_open(&m));
}

static void test_context_menu_trigger_templates(TestCaseContext *ctx)
{
    EditorContextMenu m;
    TEST_CHECK_OK(ctx, editor_context_menu_init(&m));
    TEST_CHECK_OK(ctx, editor_context_menu_open(&m, TEST_CONTEXT_MOUSE_X, TEST_CONTEXT_MOUSE_Y));

    uint32_t act = (uint32_t)CONTEXT_ACTION_NONE;
    const char *tpl = NULL;
    EngineResult res = editor_context_menu_trigger(&m, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT, &act, &tpl);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, act, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT);
    TEST_CHECK_NOT_NULL(ctx, tpl);
    TEST_CHECK_CSTR_EQ(ctx, tpl, TPL_FILENAME_MOV);
    TEST_CHECK_FALSE(ctx, editor_context_menu_is_open(&m));

    res = editor_context_menu_trigger(&m, (uint32_t)CONTEXT_ACTION_CREATE_SCENE, &act, &tpl);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, tpl, TPL_FILENAME_SCENE);

    res = editor_context_menu_trigger(&m, (uint32_t)CONTEXT_ACTION_DELETE, &act, &tpl);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NULL(ctx, tpl);
}

static void test_context_menu_invalid_arguments(TestCaseContext *ctx)
{
    EditorContextMenu m;
    TEST_CHECK_OK(ctx, editor_context_menu_init(&m));

    uint32_t act = (uint32_t)CONTEXT_ACTION_NONE;
    const char *tpl = NULL;
    TEST_CHECK_RESULT(ctx, editor_context_menu_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_menu_open(NULL, TEST_CONTEXT_MOUSE_X, TEST_CONTEXT_MOUSE_Y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_menu_close(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_context_menu_is_open(NULL));
    TEST_CHECK_RESULT(ctx, editor_context_menu_trigger(NULL, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT, &act, &tpl), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_menu_trigger(&m, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT, NULL, &tpl), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_menu_trigger(&m, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT, &act, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CONTEXT_TEST_CASES[] = {
    { TEST_CASE_CONTEXT_INIT, test_context_menu_init_and_open },
    { TEST_CASE_CONTEXT_TRIGGER, test_context_menu_trigger_templates },
    { TEST_CASE_CONTEXT_INVALID, test_context_menu_invalid_arguments }
};

void test_editor_context_menu_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_CONTEXT_MENU_SUITE_NAME,
        .cases = CONTEXT_TEST_CASES,
        .case_count = (size_t)(sizeof(CONTEXT_TEST_CASES) / sizeof(CONTEXT_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
