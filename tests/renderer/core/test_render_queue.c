#include "renderer/core/test_render_queue.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/core/render_queue.h"
#include "renderer/core/test_render_queue_defs.h"

static void test_render_queue_sort_ordering(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    RenderQueue queue;
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_RQ_INIT_CAP));

    RenderDrawCommand cmd_fg = {0};
    cmd_fg.sort_key = render_key_build((uint8_t)TEST_RQ_LAYER_FG, (uint8_t)TEST_RQ_TRANS_OPAQUE, (uint16_t)TEST_RQ_DEPTH_ZERO, TEST_RQ_MAT_A, (uint16_t)TEST_RQ_TIE_A);

    RenderDrawCommand cmd_bg = {0};
    cmd_bg.sort_key = render_key_build((uint8_t)TEST_RQ_LAYER_BG, (uint8_t)TEST_RQ_TRANS_OPAQUE, (uint16_t)TEST_RQ_DEPTH_ZERO, TEST_RQ_MAT_A, (uint16_t)TEST_RQ_TIE_A);

    RenderDrawCommand cmd_world_alpha = {0};
    cmd_world_alpha.sort_key = render_key_build((uint8_t)TEST_RQ_LAYER_WORLD, (uint8_t)TEST_RQ_TRANS_ALPHA, (uint16_t)TEST_RQ_DEPTH_MID, TEST_RQ_MAT_B, (uint16_t)TEST_RQ_TIE_B);

    RenderDrawCommand cmd_world_opaque = {0};
    cmd_world_opaque.sort_key = render_key_build((uint8_t)TEST_RQ_LAYER_WORLD, (uint8_t)TEST_RQ_TRANS_OPAQUE, (uint16_t)TEST_RQ_DEPTH_MID, TEST_RQ_MAT_A, (uint16_t)TEST_RQ_TIE_A);

    TEST_CHECK_OK(ctx, render_queue_push(&queue, &cmd_fg));
    TEST_CHECK_OK(ctx, render_queue_push(&queue, &cmd_bg));
    TEST_CHECK_OK(ctx, render_queue_push(&queue, &cmd_world_alpha));
    TEST_CHECK_OK(ctx, render_queue_push(&queue, &cmd_world_opaque));

    TEST_CHECK_U64_EQ(ctx, (uint64_t)render_queue_count(&queue), (uint64_t)(TEST_RQ_LAYER_FG + TEST_RQ_LAYER_WORLD + RENDER_SIZE_ONE));

    TEST_CHECK_OK(ctx, render_queue_sort(&queue));

    RenderDrawCommand out0 = {0};
    RenderDrawCommand out1 = {0};
    RenderDrawCommand out2 = {0};
    RenderDrawCommand out3 = {0};

    TEST_CHECK_OK(ctx, render_queue_get(&queue, RENDER_QUEUE_INDEX_ZERO, &out0));
    TEST_CHECK_OK(ctx, render_queue_get(&queue, RENDER_QUEUE_INDEX_ZERO + RENDER_INT_ONE, &out1));
    TEST_CHECK_OK(ctx, render_queue_get(&queue, RENDER_QUEUE_INDEX_ZERO + RENDER_INT_ONE + RENDER_INT_ONE, &out2));
    TEST_CHECK_OK(ctx, render_queue_get(&queue, RENDER_QUEUE_INDEX_ZERO + RENDER_INT_ONE + RENDER_INT_ONE + RENDER_INT_ONE, &out3));

    TEST_CHECK_TRUE(ctx, out0.sort_key <= out1.sort_key);
    TEST_CHECK_TRUE(ctx, out1.sort_key <= out2.sort_key);
    TEST_CHECK_TRUE(ctx, out2.sort_key <= out3.sort_key);

    TEST_CHECK_U64_EQ(ctx, out0.sort_key, cmd_bg.sort_key);
    TEST_CHECK_U64_EQ(ctx, out1.sort_key, cmd_world_opaque.sort_key);
    TEST_CHECK_U64_EQ(ctx, out2.sort_key, cmd_world_alpha.sort_key);
    TEST_CHECK_U64_EQ(ctx, out3.sort_key, cmd_fg.sort_key);

    TEST_CHECK_U32_EQ(ctx, (uint32_t)render_key_get_layer(cmd_bg.sort_key), (uint32_t)TEST_RQ_LAYER_BG);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)render_key_get_layer(cmd_fg.sort_key), (uint32_t)TEST_RQ_LAYER_FG);

    size_t world_count = render_queue_count_filtered(&queue, (uint8_t)TEST_RQ_LAYER_WORLD, (uint8_t)TEST_RQ_LAYER_WORLD);
    TEST_CHECK_SIZE_EQ(ctx, world_count, (size_t)RENDER_INT_ONE + (size_t)RENDER_INT_ONE);

    RenderDrawCommand w0 = {0};
    TEST_CHECK_OK(ctx, render_queue_get_filtered(&queue, (uint8_t)TEST_RQ_LAYER_WORLD, (uint8_t)TEST_RQ_LAYER_WORLD, RENDER_SIZE_ZERO, &w0));
    TEST_CHECK_U64_EQ(ctx, w0.sort_key, cmd_world_opaque.sort_key);

    const RenderDrawCommand *span_cmds = NULL;
    size_t span_count = RENDER_SIZE_ZERO;
    TEST_CHECK_OK(ctx, render_queue_get_layer_span(&queue, (uint8_t)TEST_RQ_LAYER_WORLD, (uint8_t)TEST_RQ_LAYER_WORLD, &span_cmds, &span_count));
    TEST_CHECK_SIZE_EQ(ctx, span_count, (size_t)RENDER_INT_ONE + (size_t)RENDER_INT_ONE);
    TEST_CHECK_TRUE(ctx, span_cmds != NULL);
    TEST_CHECK_U64_EQ(ctx, span_cmds[RENDER_SIZE_ZERO].sort_key, cmd_world_opaque.sort_key);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_render_queue_growth_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    RenderQueue queue;
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_RQ_INIT_CAP));

    for (size_t i = RENDER_SIZE_ZERO; i < TEST_RQ_PUSH_COUNT; ++i) {
        RenderDrawCommand cmd = {0};
        cmd.sort_key = (uint64_t)(TEST_RQ_PUSH_COUNT - i);
        TEST_CHECK_OK(ctx, render_queue_push(&queue, &cmd));
    }
    TEST_CHECK_U64_EQ(ctx, (uint64_t)render_queue_count(&queue), (uint64_t)TEST_RQ_PUSH_COUNT);

    TEST_CHECK_OK(ctx, render_queue_sort(&queue));

    RenderDrawCommand prev = {0};
    TEST_CHECK_OK(ctx, render_queue_get(&queue, RENDER_SIZE_ZERO, &prev));
    for (size_t i = RENDER_SIZE_ONE; i < TEST_RQ_PUSH_COUNT; ++i) {
        RenderDrawCommand curr = {0};
        TEST_CHECK_OK(ctx, render_queue_get(&queue, i, &curr));
        TEST_CHECK_TRUE(ctx, prev.sort_key <= curr.sort_key);
        prev = curr;
    }

    TEST_CHECK_OK(ctx, render_queue_clear(&queue));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)render_queue_count(&queue), RENDER_SIZE_ZERO);

    RenderDrawCommand dummy;
    const RenderDrawCommand *dummy_span = NULL;
    size_t dummy_count = RENDER_SIZE_ZERO;
    TEST_CHECK_RESULT(ctx, render_queue_get_layer_span(NULL, (uint8_t)RENDER_SIZE_ZERO, (uint8_t)RENDER_SIZE_ZERO, &dummy_span, &dummy_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_queue_get_layer_span(&queue, (uint8_t)RENDER_SIZE_ZERO, (uint8_t)RENDER_SIZE_ZERO, NULL, &dummy_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_queue_get_layer_span(&queue, (uint8_t)RENDER_SIZE_ZERO, (uint8_t)RENDER_SIZE_ZERO, &dummy_span, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_queue_get(&queue, TEST_RQ_INVALID_INDEX, &dummy), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, render_queue_init(NULL, tracked, TEST_RQ_INIT_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_queue_push(NULL, &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_queue_get(NULL, RENDER_SIZE_ZERO, &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc RENDER_QUEUE_CASES[] = {
    { TEST_RENDER_QUEUE_CASE_SORT, test_render_queue_sort_ordering },
    { TEST_RENDER_QUEUE_CASE_GROWTH, test_render_queue_growth_and_guards }
};

void test_render_queue_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RENDER_QUEUE_SUITE_NAME;
    suite.cases = RENDER_QUEUE_CASES;
    suite.case_count = sizeof(RENDER_QUEUE_CASES) / sizeof(RENDER_QUEUE_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
