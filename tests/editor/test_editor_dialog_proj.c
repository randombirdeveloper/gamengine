#include "editor/test_editor_dialog_proj.h"
#include <string.h>
#include "editor/editor_dialog_proj.h"
#include "editor/test_editor_dialog_proj_defs.h"
#include "framework/test_assertions.h"

static void test_dialog_lifecycle(TestCaseContext *ctx)
{
    EditorProjectDialog dlg;
    EngineResult res = editor_dialog_proj_init(&dlg);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_dialog_proj_is_open(&dlg));

    res = editor_dialog_proj_open(&dlg, PROJECT_DIALOG_NEW);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_dialog_proj_is_open(&dlg));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)dlg.current_type, (uint32_t)PROJECT_DIALOG_NEW);

    res = editor_dialog_proj_close(&dlg);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_dialog_proj_is_open(&dlg));
}

static void test_dialog_edit_and_confirm(TestCaseContext *ctx)
{
    EditorProjectDialog dlg;
    TEST_CHECK_OK(ctx, editor_dialog_proj_init(&dlg));
    TEST_CHECK_OK(ctx, editor_dialog_proj_open(&dlg, PROJECT_DIALOG_NEW));

    EngineResult res = editor_dialog_proj_set_name(&dlg, TEST_DLG_NAME);
    TEST_CHECK_OK(ctx, res);

    res = editor_dialog_proj_set_author(&dlg, TEST_DLG_AUTHOR);
    TEST_CHECK_OK(ctx, res);

    res = editor_dialog_proj_set_mode(&dlg, PROJECT_DIMENSION_3D);
    TEST_CHECK_OK(ctx, res);

    ProjectManifest result_manifest = {0};
    res = editor_dialog_proj_confirm(&dlg, &result_manifest);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_dialog_proj_is_open(&dlg));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)dlg.last_result, (uint32_t)PROJECT_DIALOG_RESULT_CONFIRMED);
    TEST_CHECK_CSTR_EQ(ctx, result_manifest.project_name, TEST_DLG_NAME);
    TEST_CHECK_CSTR_EQ(ctx, result_manifest.author, TEST_DLG_AUTHOR);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)result_manifest.dimension_mode, (uint32_t)PROJECT_DIMENSION_3D);
}

static void test_dialog_cancel(TestCaseContext *ctx)
{
    EditorProjectDialog dlg;
    TEST_CHECK_OK(ctx, editor_dialog_proj_init(&dlg));
    TEST_CHECK_OK(ctx, editor_dialog_proj_open(&dlg, PROJECT_DIALOG_OPEN));

    EngineResult res = editor_dialog_proj_cancel(&dlg);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_dialog_proj_is_open(&dlg));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)dlg.last_result, (uint32_t)PROJECT_DIALOG_RESULT_CANCELLED);
}

static void test_dialog_invalid_arguments(TestCaseContext *ctx)
{
    EditorProjectDialog dlg;
    TEST_CHECK_OK(ctx, editor_dialog_proj_init(&dlg));

    ProjectManifest m = {0};
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_open(NULL, PROJECT_DIALOG_NEW), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_open(&dlg, PROJECT_DIALOG_NONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_close(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_dialog_proj_is_open(NULL));
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_set_name(NULL, TEST_DLG_NAME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_set_name(&dlg, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_set_author(NULL, TEST_DLG_AUTHOR), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_set_author(&dlg, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_set_mode(NULL, PROJECT_DIMENSION_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_confirm(NULL, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_confirm(&dlg, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dialog_proj_cancel(&dlg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc DIALOG_TEST_CASES[] = {
    { TEST_CASE_DIALOG_LIFECYCLE, test_dialog_lifecycle },
    { TEST_CASE_DIALOG_EDIT_CONFIRM, test_dialog_edit_and_confirm },
    { TEST_CASE_DIALOG_CANCEL, test_dialog_cancel },
    { TEST_CASE_DIALOG_INVALID, test_dialog_invalid_arguments }
};

void test_editor_dialog_proj_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_DIALOG_PROJ_SUITE_NAME,
        .cases = DIALOG_TEST_CASES,
        .case_count = (size_t)(sizeof(DIALOG_TEST_CASES) / sizeof(DIALOG_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
