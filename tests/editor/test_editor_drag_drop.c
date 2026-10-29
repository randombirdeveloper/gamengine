#include "editor/test_editor_drag_drop.h"
#include <string.h>
#include "editor/editor_drag_drop.h"
#include "editor/test_editor_drag_drop_defs.h"
#include "framework/test_assertions.h"

static void test_drag_drop_init_state(TestCaseContext *ctx)
{
    EditorDragDrop dd;
    EngineResult res = editor_drag_drop_init(&dd);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_drag_drop_is_active(&dd));
    TEST_CHECK_TRUE(ctx, dd.type == DRAG_DROP_TYPE_NONE);
}

static void test_drag_drop_start_update_drop(TestCaseContext *ctx)
{
    EditorDragDrop dd;
    TEST_CHECK_OK(ctx, editor_drag_drop_init(&dd));

    EngineResult res = editor_drag_drop_start(&dd, DRAG_DROP_TYPE_ASSET, TEST_DRAG_PAYLOAD_ID, TEST_DRAG_TEST_LABEL, TEST_DRAG_START_X, TEST_DRAG_START_Y);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_drag_drop_is_active(&dd));
    TEST_CHECK_CSTR_EQ(ctx, dd.label, TEST_DRAG_TEST_LABEL);

    res = editor_drag_drop_update(&dd, TEST_DRAG_MOVE_X, TEST_DRAG_MOVE_Y);
    TEST_CHECK_OK(ctx, res);

    float dx = 0.0f;
    float dy = 0.0f;
    TEST_CHECK_OK(ctx, editor_drag_drop_get_delta(&dd, &dx, &dy));
    TEST_CHECK_TRUE(ctx, dx > 0.0f);
    TEST_CHECK_TRUE(ctx, dy > 0.0f);

    uint32_t out_payload = 0;
    EditorDragDropType out_type = DRAG_DROP_TYPE_NONE;
    res = editor_drag_drop_drop(&dd, TEST_DRAG_MOVE_X, TEST_DRAG_MOVE_Y, DROP_TARGET_VIEWPORT, &out_payload, &out_type);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, out_payload, TEST_DRAG_PAYLOAD_ID);
    TEST_CHECK_TRUE(ctx, out_type == DRAG_DROP_TYPE_ASSET);
    TEST_CHECK_FALSE(ctx, editor_drag_drop_is_active(&dd));
}

static void test_drag_drop_cancel_flow(TestCaseContext *ctx)
{
    EditorDragDrop dd;
    TEST_CHECK_OK(ctx, editor_drag_drop_init(&dd));

    TEST_CHECK_OK(ctx, editor_drag_drop_start(&dd, DRAG_DROP_TYPE_PALETTE, TEST_DRAG_PAYLOAD_ID, TEST_DRAG_TEST_LABEL, TEST_DRAG_START_X, TEST_DRAG_START_Y));
    TEST_CHECK_TRUE(ctx, editor_drag_drop_is_active(&dd));

    TEST_CHECK_OK(ctx, editor_drag_drop_cancel(&dd));
    TEST_CHECK_FALSE(ctx, editor_drag_drop_is_active(&dd));
    TEST_CHECK_TRUE(ctx, dd.type == DRAG_DROP_TYPE_NONE);
}

static void test_drag_drop_render_ghost_flow(TestCaseContext *ctx)
{
    EditorDragDrop dd;
    TEST_CHECK_OK(ctx, editor_drag_drop_init(&dd));

    uint32_t pixels[TEST_DRAG_FB_WIDTH * TEST_DRAG_FB_HEIGHT];
    memset(pixels, 0, sizeof(pixels));

    EngineResult res = editor_drag_drop_render_ghost(&dd, pixels, TEST_DRAG_FB_WIDTH, TEST_DRAG_FB_HEIGHT);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_OK(ctx, editor_drag_drop_start(&dd, DRAG_DROP_TYPE_HIERARCHY, TEST_DRAG_PAYLOAD_ID, TEST_DRAG_TEST_LABEL, TEST_DRAG_START_X, TEST_DRAG_START_Y));
    res = editor_drag_drop_render_ghost(&dd, pixels, TEST_DRAG_FB_WIDTH, TEST_DRAG_FB_HEIGHT);
    TEST_CHECK_OK(ctx, res);
}

static void test_drag_drop_invalid_arguments(TestCaseContext *ctx)
{
    EditorDragDrop dd;
    TEST_CHECK_OK(ctx, editor_drag_drop_init(&dd));

    uint32_t pid = 0;
    EditorDragDropType dt = DRAG_DROP_TYPE_NONE;
    float dx = 0.0f;
    float dy = 0.0f;

    TEST_CHECK_RESULT(ctx, editor_drag_drop_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_start(NULL, DRAG_DROP_TYPE_ASSET, 1, TEST_DRAG_TEST_LABEL, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_start(&dd, DRAG_DROP_TYPE_NONE, 1, TEST_DRAG_TEST_LABEL, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_update(NULL, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_drop(NULL, 0.0f, 0.0f, DROP_TARGET_VIEWPORT, &pid, &dt), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_drop(&dd, 0.0f, 0.0f, DROP_TARGET_VIEWPORT, NULL, &dt), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_drop(&dd, 0.0f, 0.0f, DROP_TARGET_VIEWPORT, &pid, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_drag_drop_is_active(NULL));
    TEST_CHECK_RESULT(ctx, editor_drag_drop_get_delta(NULL, &dx, &dy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_get_delta(&dd, NULL, &dy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_get_delta(&dd, &dx, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_drag_drop_render_ghost(NULL, NULL, 10, 10), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc DRAG_DROP_TEST_CASES[] = {
    { TEST_CASE_DRAG_DROP_INIT, test_drag_drop_init_state },
    { TEST_CASE_DRAG_DROP_FLOW, test_drag_drop_start_update_drop },
    { TEST_CASE_DRAG_DROP_CANCEL, test_drag_drop_cancel_flow },
    { TEST_CASE_DRAG_DROP_RENDER, test_drag_drop_render_ghost_flow },
    { TEST_CASE_DRAG_DROP_INVALID, test_drag_drop_invalid_arguments }
};

void test_editor_drag_drop_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_DRAG_DROP_SUITE_NAME,
        .cases = DRAG_DROP_TEST_CASES,
        .case_count = (size_t)(sizeof(DRAG_DROP_TEST_CASES) / sizeof(DRAG_DROP_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
