#include "editor/test_editor_history.h"
#include <string.h>
#include "containers/handle.h"
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_history.h"
#include "editor/test_editor_history_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

typedef struct TestTargetState {
    uint32_t value;
} TestTargetState;

static EngineResult test_apply_fn(
    void *user_data,
    const void *payload,
    size_t size)
{
    if (user_data == NULL || payload == NULL || size != sizeof(uint32_t)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    TestTargetState *state = (TestTargetState *)user_data;
    uint32_t new_val = EDITOR_U32_ZERO;
    memcpy(&new_val, payload, sizeof(uint32_t));
    state->value = new_val;
    return ENGINE_RESULT_OK;
}

static void test_editor_history_init_and_push(TestCaseContext *ctx)
{
    EditorHistory history;
    TestTargetState state = {TEST_HIST_VAL_INIT};

    TEST_CHECK_OK(ctx, editor_history_init(&history, ctx->allocator));
    TEST_CHECK_FALSE(ctx, editor_history_can_undo(&history));
    TEST_CHECK_FALSE(ctx, editor_history_can_redo(&history));

    EditorCommand cmd;
    memset(&cmd, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
    cmd.command_id = TEST_HIST_CMD_TRANSLATE;
    cmd.target_entity = resource_handle_make(TEST_HIST_SLOT_INDEX, TEST_HIST_GENERATION, TEST_HIST_RESOURCE_TYPE);
    uint32_t before = TEST_HIST_VAL_INIT;
    uint32_t after = TEST_HIST_VAL_FIRST;
    memcpy(cmd.before_state, &before, sizeof(uint32_t));
    memcpy(cmd.after_state, &after, sizeof(uint32_t));
    cmd.payload_size = sizeof(uint32_t);
    cmd.apply_fn = test_apply_fn;
    cmd.user_data = &state;

    TEST_CHECK_OK(ctx, editor_history_push(&history, &cmd));
    TEST_CHECK_TRUE(ctx, editor_history_can_undo(&history));
    TEST_CHECK_FALSE(ctx, editor_history_can_redo(&history));

    TEST_CHECK_OK(ctx, editor_history_clear(&history));
    TEST_CHECK_FALSE(ctx, editor_history_can_undo(&history));
    TEST_CHECK_FALSE(ctx, editor_history_can_redo(&history));

    TEST_CHECK_OK(ctx, editor_history_cleanup(&history));
}

static void test_editor_history_undo_and_redo(TestCaseContext *ctx)
{
    EditorHistory history;
    TestTargetState state = {TEST_HIST_VAL_INIT};

    TEST_CHECK_OK(ctx, editor_history_init(&history, ctx->allocator));

    EditorCommand cmd1;
    memset(&cmd1, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
    cmd1.command_id = TEST_HIST_CMD_TRANSLATE;
    cmd1.payload_size = sizeof(uint32_t);
    cmd1.apply_fn = test_apply_fn;
    cmd1.user_data = &state;
    uint32_t before1 = TEST_HIST_VAL_INIT;
    uint32_t after1 = TEST_HIST_VAL_FIRST;
    memcpy(cmd1.before_state, &before1, sizeof(uint32_t));
    memcpy(cmd1.after_state, &after1, sizeof(uint32_t));

    TEST_CHECK_OK(ctx, editor_history_push(&history, &cmd1));
    state.value = TEST_HIST_VAL_FIRST;

    EditorCommand cmd2;
    memset(&cmd2, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
    cmd2.command_id = TEST_HIST_CMD_COLOR;
    cmd2.payload_size = sizeof(uint32_t);
    cmd2.apply_fn = test_apply_fn;
    cmd2.user_data = &state;
    uint32_t before2 = TEST_HIST_VAL_FIRST;
    uint32_t after2 = TEST_HIST_VAL_SECOND;
    memcpy(cmd2.before_state, &before2, sizeof(uint32_t));
    memcpy(cmd2.after_state, &after2, sizeof(uint32_t));

    TEST_CHECK_OK(ctx, editor_history_push(&history, &cmd2));
    state.value = TEST_HIST_VAL_SECOND;

    TEST_CHECK_OK(ctx, editor_history_undo(&history));
    TEST_CHECK_U32_EQ(ctx, state.value, TEST_HIST_VAL_FIRST);
    TEST_CHECK_TRUE(ctx, editor_history_can_redo(&history));

    TEST_CHECK_OK(ctx, editor_history_undo(&history));
    TEST_CHECK_U32_EQ(ctx, state.value, TEST_HIST_VAL_INIT);
    TEST_CHECK_FALSE(ctx, editor_history_can_undo(&history));
    TEST_CHECK_RESULT(ctx, editor_history_undo(&history), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_history_redo(&history));
    TEST_CHECK_U32_EQ(ctx, state.value, TEST_HIST_VAL_FIRST);

    TEST_CHECK_OK(ctx, editor_history_redo(&history));
    TEST_CHECK_U32_EQ(ctx, state.value, TEST_HIST_VAL_SECOND);
    TEST_CHECK_FALSE(ctx, editor_history_can_redo(&history));
    TEST_CHECK_RESULT(ctx, editor_history_redo(&history), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_history_cleanup(&history));
}

static void test_editor_history_capacity_overflow(TestCaseContext *ctx)
{
    EditorHistory history;
    TestTargetState state = {TEST_HIST_VAL_INIT};

    TEST_CHECK_OK(ctx, editor_history_init(&history, ctx->allocator));

    for (uint32_t i = EDITOR_U32_ZERO; i < TEST_HIST_LOOP_COUNT; i += EDITOR_U32_ONE) {
        EditorCommand cmd;
        memset(&cmd, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
        cmd.command_id = TEST_HIST_CMD_TRANSLATE;
        cmd.payload_size = sizeof(uint32_t);
        cmd.apply_fn = test_apply_fn;
        cmd.user_data = &state;
        uint32_t before = i;
        uint32_t after = i + EDITOR_U32_ONE;
        memcpy(cmd.before_state, &before, sizeof(uint32_t));
        memcpy(cmd.after_state, &after, sizeof(uint32_t));
        TEST_CHECK_OK(ctx, editor_history_push(&history, &cmd));
    }

    TEST_CHECK_U32_EQ(ctx, history.count, EDITOR_HISTORY_MAX_COMMANDS);
    TEST_CHECK_TRUE(ctx, editor_history_can_undo(&history));

    TEST_CHECK_OK(ctx, editor_history_cleanup(&history));
}

static void test_editor_history_invalid_arguments(TestCaseContext *ctx)
{
    EditorHistory history;
    EditorCommand cmd;
    memset(&cmd, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
    cmd.apply_fn = test_apply_fn;

    TEST_CHECK_RESULT(ctx, editor_history_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_init(&history, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_push(NULL, &cmd), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_push(&history, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_undo(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_history_redo(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_history_can_undo(NULL));
    TEST_CHECK_FALSE(ctx, editor_history_can_redo(NULL));
    TEST_CHECK_RESULT(ctx, editor_history_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_history_init(&history, ctx->allocator));
    EditorCommand no_fn_cmd;
    memset(&no_fn_cmd, (int)EDITOR_U32_ZERO, sizeof(EditorCommand));
    TEST_CHECK_RESULT(ctx, editor_history_push(&history, &no_fn_cmd), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, editor_history_cleanup(&history));
}

static const TestCaseDesc k_editor_history_cases[] = {
    {TEST_CASE_EDITOR_HISTORY_INIT, test_editor_history_init_and_push},
    {TEST_CASE_EDITOR_HISTORY_UNDO_REDO, test_editor_history_undo_and_redo},
    {TEST_CASE_EDITOR_HISTORY_CAPACITY, test_editor_history_capacity_overflow},
    {TEST_CASE_EDITOR_HISTORY_INVALID, test_editor_history_invalid_arguments}
};

void test_editor_history_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_HISTORY_SUITE_NAME;
    suite.cases = k_editor_history_cases;
    suite.case_count = sizeof(k_editor_history_cases) / sizeof(k_editor_history_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
