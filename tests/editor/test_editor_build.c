#include "editor/test_editor_build.h"
#include <string.h>
#include "editor/editor_build.h"
#include "editor/test_editor_build_defs.h"
#include "framework/test_assertions.h"

static void test_build_init_state(TestCaseContext *ctx)
{
    EditorBuild b;
    EngineResult res = editor_build_init(&b);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_build_is_dialog_open(&b));
    TEST_CHECK_TRUE(ctx, editor_build_get_state(&b) == BUILD_STATE_IDLE);
    TEST_CHECK_U32_EQ(ctx, editor_build_get_progress(&b), 0U);
}

static void test_build_execute_lifecycle(TestCaseContext *ctx)
{
    EditorBuild b;
    TEST_CHECK_OK(ctx, editor_build_init(&b));
    TEST_CHECK_OK(ctx, editor_build_set_config(&b, TEST_BUILD_PROJ_NAME, TEST_BUILD_EXE_PATH, TEST_BUILD_SCENE));
    TEST_CHECK_CSTR_EQ(ctx, b.project_name, TEST_BUILD_PROJ_NAME);
    TEST_CHECK_CSTR_EQ(ctx, b.output_exe_path, TEST_BUILD_EXE_PATH);

    TEST_CHECK_OK(ctx, editor_build_start(&b));
    TEST_CHECK_TRUE(ctx, editor_build_get_state(&b) == BUILD_STATE_CONFIGURING);
    TEST_CHECK_TRUE(ctx, editor_build_get_progress(&b) > 0U);

    TEST_CHECK_OK(ctx, editor_build_step(&b));
    TEST_CHECK_TRUE(ctx, editor_build_get_state(&b) == BUILD_STATE_PACKAGING);

    TEST_CHECK_OK(ctx, editor_build_step(&b));
    TEST_CHECK_TRUE(ctx, editor_build_get_state(&b) == BUILD_STATE_COMPILING);

    TEST_CHECK_OK(ctx, editor_build_step(&b));
    TEST_CHECK_TRUE(ctx, editor_build_get_state(&b) == BUILD_STATE_SUCCESS);
    TEST_CHECK_U32_EQ(ctx, editor_build_get_progress(&b), 100U);
}

static void test_build_dialog_and_click(TestCaseContext *ctx)
{
    EditorBuild b;
    TEST_CHECK_OK(ctx, editor_build_init(&b));
    TEST_CHECK_OK(ctx, editor_build_open_dialog(&b));
    TEST_CHECK_TRUE(ctx, editor_build_is_dialog_open(&b));

    bool run_game = false;
    float click_x = (float)(TEST_BUILD_FB_W / 2U);
    float click_y = (float)(TEST_BUILD_FB_H / 2U) + 95.0f;

    EngineResult res = editor_build_handle_click(&b, click_x, click_y, TEST_BUILD_FB_W, TEST_BUILD_FB_H, &run_game);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_OK(ctx, editor_build_close_dialog(&b));
    TEST_CHECK_FALSE(ctx, editor_build_is_dialog_open(&b));
}

static void test_build_render_flow(TestCaseContext *ctx)
{
    EditorBuild b;
    TEST_CHECK_OK(ctx, editor_build_init(&b));
    TEST_CHECK_OK(ctx, editor_build_open_dialog(&b));

    uint32_t pixels[TEST_BUILD_FB_W * TEST_BUILD_FB_H];
    memset(pixels, 0, sizeof(pixels));

    EngineResult res = editor_build_render_dialog(&b, pixels, TEST_BUILD_FB_W, TEST_BUILD_FB_H);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_OK(ctx, editor_build_execute_all(&b));
    res = editor_build_render_dialog(&b, pixels, TEST_BUILD_FB_W, TEST_BUILD_FB_H);
    TEST_CHECK_OK(ctx, res);
}

static void test_build_invalid_arguments(TestCaseContext *ctx)
{
    EditorBuild b;
    TEST_CHECK_OK(ctx, editor_build_init(&b));
    bool run = false;

    TEST_CHECK_RESULT(ctx, editor_build_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_open_dialog(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_close_dialog(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_build_is_dialog_open(NULL));
    TEST_CHECK_RESULT(ctx, editor_build_set_config(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_start(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_step(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_execute_all(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, editor_build_get_state(NULL) == BUILD_STATE_IDLE);
    TEST_CHECK_U32_EQ(ctx, editor_build_get_progress(NULL), 0U);
    TEST_CHECK_RESULT(ctx, editor_build_render_dialog(NULL, NULL, 10, 10), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_handle_click(NULL, 0.0f, 0.0f, 100, 100, &run), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_build_handle_click(&b, 0.0f, 0.0f, 100, 100, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc BUILD_TEST_CASES[] = {
    { TEST_CASE_BUILD_INIT, test_build_init_state },
    { TEST_CASE_BUILD_EXECUTE, test_build_execute_lifecycle },
    { TEST_CASE_BUILD_DIALOG, test_build_dialog_and_click },
    { TEST_CASE_BUILD_RENDER, test_build_render_flow },
    { TEST_CASE_BUILD_INVALID, test_build_invalid_arguments }
};

void test_editor_build_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_BUILD_SUITE_NAME,
        .cases = BUILD_TEST_CASES,
        .case_count = (size_t)(sizeof(BUILD_TEST_CASES) / sizeof(BUILD_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
