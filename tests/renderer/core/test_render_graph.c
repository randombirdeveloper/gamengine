#include "renderer/core/test_render_graph.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/core/test_render_graph_defs.h"

typedef struct MockPassData {
    uint32_t prepare_count;
    uint32_t execute_count;
    uint32_t cleanup_count;
} MockPassData;

static EngineResult mock_pass_prepare(void *self, RenderGraphContext *ctx)
{
    (void)ctx;
    MockPassData *data = (MockPassData *)self;
    if (data != NULL) {
        data->prepare_count += TEST_MOCK_CALL_ONE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult mock_pass_execute(void *self, RenderGraphContext *ctx)
{
    (void)ctx;
    MockPassData *data = (MockPassData *)self;
    if (data != NULL) {
        data->execute_count += TEST_MOCK_CALL_ONE;
    }
    return ENGINE_RESULT_OK;
}

static void mock_pass_cleanup(void *self, Allocator *allocator)
{
    (void)allocator;
    MockPassData *data = (MockPassData *)self;
    if (data != NULL) {
        data->cleanup_count += TEST_MOCK_CALL_ONE;
    }
}

static const RenderPassVTable MOCK_PASS_VTABLE = {
    mock_pass_prepare,
    mock_pass_execute,
    mock_pass_cleanup
};

static void test_render_graph_registration_and_execution(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    RenderGraph graph;
    TEST_CHECK_OK(ctx, render_graph_init(&graph, tracked));

    MockPassData pass_a = {0};
    MockPassData pass_b = {0};

    TEST_CHECK_OK(ctx, render_graph_add_pass(&graph, TEST_PASS_A_NAME, &MOCK_PASS_VTABLE, &pass_a));
    TEST_CHECK_OK(ctx, render_graph_add_pass(&graph, TEST_PASS_B_NAME, &MOCK_PASS_VTABLE, &pass_b));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)render_graph_pass_count(&graph), (uint64_t)TEST_MOCK_PASS_COUNT);

    RenderGraphContext exec_ctx = {0};
    TEST_CHECK_OK(ctx, render_graph_execute(&graph, &exec_ctx));

    TEST_CHECK_U32_EQ(ctx, pass_a.prepare_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, pass_a.execute_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, pass_b.prepare_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, pass_b.execute_count, TEST_MOCK_CALL_ONE);

    TEST_CHECK_OK(ctx, render_graph_set_pass_enabled(&graph, TEST_PASS_B_NAME, false));
    TEST_CHECK_OK(ctx, render_graph_execute(&graph, &exec_ctx));

    TEST_CHECK_U32_EQ(ctx, pass_a.prepare_count, TEST_MOCK_CALL_TWO);
    TEST_CHECK_U32_EQ(ctx, pass_a.execute_count, TEST_MOCK_CALL_TWO);
    TEST_CHECK_U32_EQ(ctx, pass_b.prepare_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, pass_b.execute_count, TEST_MOCK_CALL_ONE);

    TEST_CHECK_OK(ctx, render_graph_cleanup(&graph));
    TEST_CHECK_U32_EQ(ctx, pass_a.cleanup_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, pass_b.cleanup_count, TEST_MOCK_CALL_ONE);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_render_graph_guards_and_capacity(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    RenderGraph graph;
    TEST_CHECK_OK(ctx, render_graph_init(&graph, tracked));

    TEST_CHECK_RESULT(ctx, render_graph_init(NULL, tracked), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_graph_add_pass(NULL, TEST_PASS_A_NAME, &MOCK_PASS_VTABLE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_graph_add_pass(&graph, NULL, &MOCK_PASS_VTABLE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_graph_add_pass(&graph, TEST_PASS_A_NAME, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_graph_execute(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_graph_set_pass_enabled(&graph, TEST_PASS_UNKNOWN_NAME, true), ENGINE_RESULT_ERR_NOT_FOUND);

    for (size_t i = RENDER_SIZE_ZERO; i < RENDER_GRAPH_MAX_PASSES; ++i) {
        TEST_CHECK_OK(ctx, render_graph_add_pass(&graph, TEST_PASS_A_NAME, &MOCK_PASS_VTABLE, NULL));
    }
    TEST_CHECK_RESULT(ctx, render_graph_add_pass(&graph, TEST_PASS_A_NAME, &MOCK_PASS_VTABLE, NULL), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_OK(ctx, render_graph_cleanup(&graph));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc RENDER_GRAPH_CASES[] = {
    { TEST_RENDER_GRAPH_CASE_EXEC, test_render_graph_registration_and_execution },
    { TEST_RENDER_GRAPH_CASE_GUARDS, test_render_graph_guards_and_capacity }
};

void test_render_graph_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RENDER_GRAPH_SUITE_NAME;
    suite.cases = RENDER_GRAPH_CASES;
    suite.case_count = sizeof(RENDER_GRAPH_CASES) / sizeof(RENDER_GRAPH_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
