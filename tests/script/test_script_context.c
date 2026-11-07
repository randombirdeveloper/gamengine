#include "script/test_script_context.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "script/script_context.h"
#include "script/script_defs.h"
#include "script/test_script_context_defs.h"

static EngineResult dummy_native_fn(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size)
{
    (void)user_data;
    (void)in_args;
    (void)in_size;
    if (out_res == NULL || out_size != sizeof(uint32_t)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t *res = (uint32_t *)out_res;
    *res = TEST_SCRIPT_MAGIC_VAL;
    return ENGINE_RESULT_OK;
}

static void test_script_context_init_and_state(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)script_ctx.state, (uint32_t)SCRIPT_STATE_READY);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)script_ctx.default_language, (uint32_t)SCRIPT_LANG_LUA_54);
    TEST_CHECK_U32_EQ(ctx, script_ctx.binding_count, SCRIPT_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, script_ctx.script_count, SCRIPT_U32_ZERO);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static void test_script_context_register_and_call(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));

    TEST_CHECK_OK(ctx, script_context_register_function(&script_ctx, "get_magic", dummy_native_fn, NULL));
    TEST_CHECK_U32_EQ(ctx, script_ctx.binding_count, SCRIPT_U32_ONE);

    const ScriptBinding *binding = NULL;
    TEST_CHECK_OK(ctx, script_context_find_binding(&script_ctx, "get_magic", &binding));
    TEST_CHECK_TRUE(ctx, binding != NULL);

    uint32_t result_val = SCRIPT_U32_ZERO;
    TEST_CHECK_OK(ctx, script_context_call_binding(&script_ctx, "get_magic", NULL, SCRIPT_SIZE_ZERO, &result_val, sizeof(uint32_t)));
    TEST_CHECK_U32_EQ(ctx, result_val, TEST_SCRIPT_MAGIC_VAL);

    TEST_CHECK_RESULT(ctx, script_context_call_binding(&script_ctx, "nonexistent", NULL, SCRIPT_SIZE_ZERO, &result_val, sizeof(uint32_t)), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static void test_script_context_load_and_unload(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));

    uint32_t s_idx = SCRIPT_U32_ZERO;
    TEST_CHECK_OK(ctx, script_context_load_script(&script_ctx, TEST_SCRIPT_NAME_ONE, TEST_SCRIPT_PATH_ONE, SCRIPT_LANG_LUA_54, &s_idx));
    TEST_CHECK_U32_EQ(ctx, s_idx, SCRIPT_U32_ZERO);

    uint32_t count = SCRIPT_U32_ZERO;
    TEST_CHECK_OK(ctx, script_context_get_script_count(&script_ctx, &count));
    TEST_CHECK_U32_EQ(ctx, count, SCRIPT_U32_ONE);

    TEST_CHECK_OK(
        ctx,
        script_context_execute_chunk(
            &script_ctx,
            TEST_SCRIPT_NAME_ONE,
            sizeof(TEST_SCRIPT_NAME_ONE) - SCRIPT_SIZE_ONE));
    BlueprintGraph bp_graph = {0};
    TEST_CHECK_OK(ctx, blueprint_graph_init(&bp_graph, ctx->allocator));
    TEST_CHECK_OK(ctx, script_context_execute_blueprint(&script_ctx, &bp_graph, SCRIPT_DEFAULT_BP_MAX_STEPS));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&bp_graph));

    TEST_CHECK_OK(ctx, script_context_unload_script(&script_ctx, s_idx));
    TEST_CHECK_OK(ctx, script_context_get_script_count(&script_ctx, &count));
    TEST_CHECK_U32_EQ(ctx, count, SCRIPT_U32_ZERO);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static void test_script_context_invalid_arguments(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));

    TEST_CHECK_RESULT(ctx, script_context_init(NULL, ctx->allocator, SCRIPT_LANG_LUA_54), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_init(&script_ctx, NULL, SCRIPT_LANG_LUA_54), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, script_context_register_function(NULL, "fn", dummy_native_fn, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_register_function(&script_ctx, NULL, dummy_native_fn, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_register_function(&script_ctx, "fn", NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, script_context_find_binding(NULL, "fn", NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_call_binding(NULL, "fn", NULL, SCRIPT_SIZE_ZERO, NULL, SCRIPT_SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, script_context_load_script(NULL, "n", "p", SCRIPT_LANG_LUA_54, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_unload_script(NULL, SCRIPT_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_unload_script(&script_ctx, SCRIPT_MAX_LOADED_SCRIPTS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, script_context_get_script_count(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_context_execute_chunk(NULL, NULL, SCRIPT_SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static const TestCaseDesc k_script_ctx_cases[] = {
    {TEST_CASE_SCRIPT_CTX_INIT, test_script_context_init_and_state},
    {TEST_CASE_SCRIPT_CTX_REGISTER, test_script_context_register_and_call},
    {TEST_CASE_SCRIPT_CTX_SCRIPTS, test_script_context_load_and_unload},
    {TEST_CASE_SCRIPT_CTX_INVALID, test_script_context_invalid_arguments}
};

void test_script_context_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)SCRIPT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_SCRIPT_CTX_SUITE_NAME;
    suite.cases = k_script_ctx_cases;
    suite.case_count = sizeof(k_script_ctx_cases) / sizeof(k_script_ctx_cases[SCRIPT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
