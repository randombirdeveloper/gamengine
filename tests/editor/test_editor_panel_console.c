#include "editor/test_editor_panel_console.h"
#include <string.h>
#include "editor/editor_panel_console.h"
#include "editor/test_editor_panel_console_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

static void test_editor_panel_console_init_and_log(TestCaseContext *ctx)
{
    EditorPanelConsole panel;
    TEST_CHECK_OK(ctx, editor_panel_console_init(&panel, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, panel.entry_count, EDITOR_U32_ZERO);

    TEST_CHECK_OK(ctx, editor_panel_console_log(&panel, TEST_CONSOLE_MSG_INFO, EDITOR_CONSOLE_SEV_INFO, TEST_CONSOLE_TIMESTAMP));
    TEST_CHECK_OK(ctx, editor_panel_console_log(&panel, TEST_CONSOLE_MSG_WARN, EDITOR_CONSOLE_SEV_WARN, TEST_CONSOLE_TIMESTAMP));
    TEST_CHECK_OK(ctx, editor_panel_console_log(&panel, TEST_CONSOLE_MSG_ERR, EDITOR_CONSOLE_SEV_ERROR, TEST_CONSOLE_TIMESTAMP));
    TEST_CHECK_U32_EQ(ctx, panel.entry_count, EDITOR_U32_THREE);

    const EditorConsoleEntry *entry = NULL;
    TEST_CHECK_OK(ctx, editor_panel_console_get_entry(&panel, EDITOR_U32_ZERO, &entry));
    TEST_CHECK_TRUE(ctx, entry != NULL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)entry->severity, (uint32_t)EDITOR_CONSOLE_SEV_INFO);

    uint32_t count = EDITOR_U32_ZERO;
    TEST_CHECK_OK(ctx, editor_panel_console_get_count(&panel, &count));
    TEST_CHECK_U32_EQ(ctx, count, EDITOR_U32_THREE);

    TEST_CHECK_OK(ctx, editor_panel_console_cleanup(&panel));
}

static void test_editor_panel_console_clear_and_ring(TestCaseContext *ctx)
{
    EditorPanelConsole panel;
    TEST_CHECK_OK(ctx, editor_panel_console_init(&panel, ctx->allocator));

    for (uint32_t i = EDITOR_U32_ZERO; i < EDITOR_CONSOLE_MAX_ENTRIES + EDITOR_U32_FIVE; ++i) {
        TEST_CHECK_OK(ctx, editor_panel_console_log(&panel, "msg", EDITOR_CONSOLE_SEV_INFO, (uint64_t)i));
    }
    TEST_CHECK_U32_EQ(ctx, panel.entry_count, EDITOR_CONSOLE_MAX_ENTRIES);

    TEST_CHECK_OK(ctx, editor_panel_console_clear(&panel));
    TEST_CHECK_U32_EQ(ctx, panel.entry_count, EDITOR_U32_ZERO);

    TEST_CHECK_OK(ctx, editor_panel_console_cleanup(&panel));
}

static void test_editor_panel_console_severity_mask(TestCaseContext *ctx)
{
    EditorPanelConsole panel;
    TEST_CHECK_OK(ctx, editor_panel_console_init(&panel, ctx->allocator));

    uint32_t mask = (uint32_t)EDITOR_U32_ONE;
    TEST_CHECK_OK(ctx, editor_panel_console_set_severity_mask(&panel, mask));
    TEST_CHECK_U32_EQ(ctx, panel.severity_mask, mask);

    TEST_CHECK_OK(ctx, editor_panel_console_cleanup(&panel));
}

static void test_editor_panel_console_invalid_arguments(TestCaseContext *ctx)
{
    EditorPanelConsole panel;
    TEST_CHECK_OK(ctx, editor_panel_console_init(&panel, ctx->allocator));

    TEST_CHECK_RESULT(ctx, editor_panel_console_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_init(&panel, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_panel_console_log(NULL, "m", EDITOR_CONSOLE_SEV_INFO, (uint64_t)EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_log(&panel, NULL, EDITOR_CONSOLE_SEV_INFO, (uint64_t)EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_panel_console_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_set_severity_mask(NULL, EDITOR_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_get_entry(NULL, EDITOR_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_console_get_count(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_panel_console_cleanup(&panel));
}

static const TestCaseDesc k_console_cases[] = {
    {TEST_CASE_CONSOLE_INIT, test_editor_panel_console_init_and_log},
    {TEST_CASE_CONSOLE_CLEAR, test_editor_panel_console_clear_and_ring},
    {TEST_CASE_CONSOLE_MASK, test_editor_panel_console_severity_mask},
    {TEST_CASE_CONSOLE_INVALID, test_editor_panel_console_invalid_arguments}
};

void test_editor_panel_console_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_CONSOLE_SUITE_NAME;
    suite.cases = k_console_cases;
    suite.case_count = sizeof(k_console_cases) / sizeof(k_console_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
