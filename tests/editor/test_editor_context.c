#include "editor/test_editor_context.h"
#include <string.h>
#include "containers/handle.h"
#include "core/engine_result.h"
#include "editor/editor_context.h"
#include "editor/editor_defs.h"
#include "editor/test_editor_context_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_context_init_and_modes(TestCaseContext *ctx)
{
    EditorContext editor_ctx;

    TEST_CHECK_OK(ctx, editor_context_init(&editor_ctx, ctx->allocator));
    TEST_CHECK_TRUE(ctx, editor_ctx.mode == EDITOR_MODE_2D);
    TEST_CHECK_TRUE(ctx, editor_ctx.tool == EDITOR_TOOL_SELECT);
    TEST_CHECK_FALSE(ctx, editor_ctx.has_selection);
    TEST_CHECK_FALSE(ctx, editor_ctx.is_scene_dirty);
    TEST_CHECK_FALSE(ctx, editor_ctx.is_playing);

    TEST_CHECK_OK(ctx, editor_context_set_mode(&editor_ctx, EDITOR_MODE_3D));
    TEST_CHECK_TRUE(ctx, editor_ctx.mode == EDITOR_MODE_3D);

    TEST_CHECK_OK(ctx, editor_context_set_tool(&editor_ctx, EDITOR_TOOL_TRANSLATE));
    TEST_CHECK_TRUE(ctx, editor_ctx.tool == EDITOR_TOOL_TRANSLATE);

    TEST_CHECK_OK(ctx, editor_context_set_tool(&editor_ctx, EDITOR_TOOL_ROTATE));
    TEST_CHECK_TRUE(ctx, editor_ctx.tool == EDITOR_TOOL_ROTATE);

    TEST_CHECK_OK(ctx, editor_context_set_tool(&editor_ctx, EDITOR_TOOL_SCALE));
    TEST_CHECK_TRUE(ctx, editor_ctx.tool == EDITOR_TOOL_SCALE);

    editor_context_set_mouse_pos(&editor_ctx, TEST_CTX_MOUSE_X, TEST_CTX_MOUSE_Y);
    TEST_CHECK_TRUE(ctx, editor_ctx.mouse_x == TEST_CTX_MOUSE_X);
    editor_context_set_mouse_down(&editor_ctx, true);
    TEST_CHECK_TRUE(ctx, editor_ctx.is_mouse_down);
    editor_context_set_mouse_pos(NULL, TEST_CTX_ZERO_F32, TEST_CTX_ZERO_F32);
    editor_context_set_mouse_down(NULL, false);

    TEST_CHECK_OK(ctx, editor_context_cleanup(&editor_ctx));
}

static void test_editor_context_selection_and_dirty(TestCaseContext *ctx)
{
    EditorContext editor_ctx;

    TEST_CHECK_OK(ctx, editor_context_init(&editor_ctx, ctx->allocator));
    Handle entity = resource_handle_make(TEST_CTX_SLOT_INDEX, TEST_CTX_GENERATION, TEST_CTX_RESOURCE_TYPE);

    TEST_CHECK_OK(ctx, editor_context_select_entity(&editor_ctx, entity));
    TEST_CHECK_TRUE(ctx, editor_ctx.has_selection);
    TEST_CHECK_TRUE(ctx, resource_handle_equals(editor_ctx.selected_entity, entity));

    TEST_CHECK_OK(ctx, editor_context_set_dirty(&editor_ctx, true));
    TEST_CHECK_TRUE(ctx, editor_ctx.is_scene_dirty);

    TEST_CHECK_OK(ctx, editor_context_set_dirty(&editor_ctx, false));
    TEST_CHECK_FALSE(ctx, editor_ctx.is_scene_dirty);

    TEST_CHECK_OK(ctx, editor_context_add_entity(&editor_ctx));
    TEST_CHECK_TRUE(ctx, editor_ctx.entity_count > EDITOR_ENTITIES_INITIAL_COUNT);
    TEST_CHECK_OK(ctx, editor_context_remove_entity(&editor_ctx));

    TEST_CHECK_OK(ctx, editor_context_clear_selection(&editor_ctx));
    TEST_CHECK_FALSE(ctx, editor_ctx.has_selection);

    TEST_CHECK_OK(ctx, editor_context_cleanup(&editor_ctx));
}

static void test_editor_context_play_state_and_time(TestCaseContext *ctx)
{
    EditorContext editor_ctx;

    TEST_CHECK_OK(ctx, editor_context_init(&editor_ctx, ctx->allocator));

    TEST_CHECK_OK(ctx, editor_context_set_play_state(&editor_ctx, true));
    TEST_CHECK_TRUE(ctx, editor_ctx.is_playing);
    TEST_CHECK_TRUE(ctx, editor_ctx.mode == EDITOR_MODE_PLAY);

    TEST_CHECK_OK(ctx, editor_context_advance_play_time(&editor_ctx, TEST_CTX_DELTA_TIME));
    TEST_CHECK_FLOAT_NEAR(ctx, editor_ctx.play_time, TEST_CTX_DELTA_TIME, TEST_CTX_TIME_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_context_set_play_state(&editor_ctx, false));
    TEST_CHECK_FALSE(ctx, editor_ctx.is_playing);
    TEST_CHECK_TRUE(ctx, editor_ctx.mode == EDITOR_MODE_2D);

    float frozen_time = editor_ctx.play_time;
    TEST_CHECK_OK(ctx, editor_context_advance_play_time(&editor_ctx, TEST_CTX_DELTA_TIME));
    TEST_CHECK_FLOAT_NEAR(ctx, editor_ctx.play_time, frozen_time, TEST_CTX_TIME_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_context_cleanup(&editor_ctx));
}

static void test_editor_context_invalid_arguments(TestCaseContext *ctx)
{
    EditorContext editor_ctx;
    Handle entity = resource_handle_make(TEST_CTX_SLOT_INDEX, TEST_CTX_GENERATION, TEST_CTX_RESOURCE_TYPE);

    TEST_CHECK_RESULT(ctx, editor_context_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_init(&editor_ctx, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_set_mode(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_set_tool(NULL, EDITOR_TOOL_SELECT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_select_entity(NULL, entity), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_clear_selection(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_set_dirty(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_set_play_state(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_add_entity(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_remove_entity(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_context_advance_play_time(NULL, TEST_CTX_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_context_init(&editor_ctx, ctx->allocator));
    TEST_CHECK_RESULT(ctx, editor_context_advance_play_time(&editor_ctx, TEST_CTX_INVALID_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, editor_context_cleanup(&editor_ctx));
}

static const TestCaseDesc k_editor_context_cases[] = {
    {TEST_CASE_EDITOR_CONTEXT_INIT, test_editor_context_init_and_modes},
    {TEST_CASE_EDITOR_CONTEXT_SELECTION, test_editor_context_selection_and_dirty},
    {TEST_CASE_EDITOR_CONTEXT_PLAY, test_editor_context_play_state_and_time},
    {TEST_CASE_EDITOR_CONTEXT_INVALID, test_editor_context_invalid_arguments}
};

void test_editor_context_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_CONTEXT_SUITE_NAME;
    suite.cases = k_editor_context_cases;
    suite.case_count = sizeof(k_editor_context_cases) / sizeof(k_editor_context_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
