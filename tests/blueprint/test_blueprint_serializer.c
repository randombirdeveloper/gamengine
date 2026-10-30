#include "blueprint/test_blueprint_serializer.h"
#include <string.h>
#include "blueprint/blueprint_serializer.h"
#include "blueprint/test_blueprint_serializer_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_blueprint_serializer_nominal_roundtrip(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    BlueprintGraph src_graph = {0};
    TEST_CHECK_OK(ctx, blueprint_graph_init(&src_graph, tracked));

    uint32_t node1 = 0;
    uint32_t node2 = 0;
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(
        &src_graph, BLUEPRINT_NODE_KIND_EVENT, 0, "OnStart", 0.0f, 0.0f, &node1));
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(
        &src_graph, BLUEPRINT_NODE_KIND_ACTION, 1, TEST_BP_NODE_NAME, TEST_BP_POS_X, TEST_BP_POS_Y, &node2));

    BlueprintNode *n1 = NULL;
    BlueprintNode *n2 = NULL;
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&src_graph, node1, &n1));
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&src_graph, node2, &n2));

    BlueprintValue dummy = {0};
    uint32_t pin_out = 0;
    uint32_t pin_in = 0;
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(n1, "out", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_OUTPUT, dummy, &pin_out));
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(n2, "in", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_INPUT, dummy, &pin_in));

    TEST_CHECK_OK(ctx, blueprint_graph_connect(&src_graph, node1, pin_out, node2, pin_in));

    BlueprintValue var_val = {0};
    var_val.type = BLUEPRINT_PIN_TYPE_FLOAT;
    var_val.as.val_f32 = TEST_BP_VAR_VAL;
    uint32_t var_idx = 0;
    TEST_CHECK_OK(ctx, blueprint_graph_add_variable(&src_graph, TEST_BP_VAR_NAME, BLUEPRINT_PIN_TYPE_FLOAT, var_val, &var_idx));

    uint8_t *bytes = NULL;
    size_t size = 0;
    TEST_CHECK_OK(ctx, blueprint_serializer_save(&src_graph, tracked, &bytes, &size));
    TEST_CHECK_TRUE(ctx, bytes != NULL);
    TEST_CHECK_TRUE(ctx, size > sizeof(BlueprintDiskHeader));

    BlueprintGraph dst_graph = {0};
    TEST_CHECK_OK(ctx, blueprint_serializer_load(&dst_graph, tracked, bytes, size));
    TEST_CHECK_U32_EQ(ctx, dst_graph.node_count, src_graph.node_count);
    TEST_CHECK_U32_EQ(ctx, dst_graph.connection_count, src_graph.connection_count);
    TEST_CHECK_U32_EQ(ctx, dst_graph.variable_count, src_graph.variable_count);

    const BlueprintNode *found_node = NULL;
    TEST_CHECK_OK(ctx, blueprint_graph_get_node_const(&dst_graph, node2, &found_node));
    TEST_CHECK_TRUE(ctx, found_node != NULL);
    TEST_CHECK_CSTR_EQ(ctx, found_node->name, TEST_BP_NODE_NAME);

    TEST_CHECK_OK(ctx, allocator_free(tracked, bytes, size));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&src_graph));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&dst_graph));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_blueprint_serializer_guards_and_corrupt(TestCaseContext *ctx)
{
    BlueprintGraph graph = {0};
    uint8_t *bytes = NULL;
    size_t size = 0;

    TEST_CHECK_RESULT(ctx, blueprint_serializer_save(NULL, ctx->allocator, &bytes, &size), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_save(&graph, NULL, &bytes, &size), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_save(&graph, ctx->allocator, NULL, &size), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_save(&graph, ctx->allocator, &bytes, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_serializer_load(NULL, ctx->allocator, (const uint8_t *)"abc", 3), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_load(&graph, NULL, (const uint8_t *)"abc", 3), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_load(&graph, ctx->allocator, NULL, 3), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_serializer_load(&graph, ctx->allocator, (const uint8_t *)"abc", 3), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    uint8_t corrupt_buf[sizeof(BlueprintDiskHeader)];
    memset(corrupt_buf, 0, sizeof(corrupt_buf));
    TEST_CHECK_RESULT(ctx, blueprint_serializer_load(&graph, ctx->allocator, corrupt_buf, sizeof(corrupt_buf)), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
}

static void test_blueprint_serializer_oom_sweep(TestCaseContext *ctx)
{
    BlueprintGraph graph = {0};
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    uint32_t node_id = 0;
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_EVENT, 0, "Test", 0, 0, &node_id));

    for (size_t fail_idx = 1; fail_idx <= 2; ++fail_idx) {
        FailingAllocator failing = {0};
        Allocator *failing_alloc = NULL;
        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;

        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
        TEST_CHECK_OK(ctx, failing_allocator_init(&failing, tracked, fail_idx, false, &failing_alloc));

        uint8_t *bytes = NULL;
        size_t size = 0;
        EngineResult res = blueprint_serializer_save(&graph, failing_alloc, &bytes, &size);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, allocator_free(failing_alloc, bytes, size));
        }

        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }

    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static const TestCaseDesc BLUEPRINT_SERIALIZER_CASES[] = {
    { TEST_BLUEPRINT_SERIALIZER_CASE_NOMINAL, test_blueprint_serializer_nominal_roundtrip },
    { TEST_BLUEPRINT_SERIALIZER_CASE_GUARDS, test_blueprint_serializer_guards_and_corrupt },
    { TEST_BLUEPRINT_SERIALIZER_CASE_OOM, test_blueprint_serializer_oom_sweep }
};

void test_blueprint_serializer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_BLUEPRINT_SERIALIZER_SUITE_NAME;
    suite.cases = BLUEPRINT_SERIALIZER_CASES;
    suite.case_count = sizeof(BLUEPRINT_SERIALIZER_CASES) / sizeof(BLUEPRINT_SERIALIZER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
