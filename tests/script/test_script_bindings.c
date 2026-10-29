#include "script/test_script_bindings.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "math/vec3.h"
#include "script/script_bindings.h"
#include "script/script_defs.h"
#include "script/test_script_bindings_defs.h"

typedef struct ScriptVec3BinaryArgs
{
    Vec3 a;
    Vec3 b;
} ScriptVec3BinaryArgs;

static void test_script_bindings_math_vec3(TestCaseContext *ctx)
{
    ScriptVec3BinaryArgs args;
    args.a = vec3_create(TEST_VEC3_A_X, TEST_VEC3_A_Y, TEST_VEC3_A_Z);
    args.b = vec3_create(TEST_VEC3_B_X, TEST_VEC3_B_Y, TEST_VEC3_B_Z);

    Vec3 sum_res;
    memset(&sum_res, (int)SCRIPT_U32_ZERO, sizeof(Vec3));
    TEST_CHECK_OK(ctx, script_binding_math_vec3_add(NULL, &args, sizeof(args), &sum_res, sizeof(Vec3)));
    TEST_CHECK_TRUE(ctx, sum_res.x >= (TEST_VEC3_A_X + TEST_VEC3_B_X) - SCRIPT_F32_EPSILON && sum_res.x <= (TEST_VEC3_A_X + TEST_VEC3_B_X) + SCRIPT_F32_EPSILON);

    float dot_res = SCRIPT_F32_ZERO;
    TEST_CHECK_OK(ctx, script_binding_math_vec3_dot(NULL, &args, sizeof(args), &dot_res, sizeof(float)));
    TEST_CHECK_TRUE(ctx, dot_res >= TEST_VEC3_EXPECTED_DOT - SCRIPT_F32_EPSILON && dot_res <= TEST_VEC3_EXPECTED_DOT + SCRIPT_F32_EPSILON);
}

static void test_script_bindings_engine_log(TestCaseContext *ctx)
{
    const char msg[] = "test log message";
    TEST_CHECK_OK(ctx, script_binding_engine_log(NULL, msg, sizeof(msg), NULL, SCRIPT_SIZE_ZERO));
}

static void test_script_bindings_register_all(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));

    TEST_CHECK_OK(ctx, script_bindings_register_all(&script_ctx));
    TEST_CHECK_TRUE(ctx, script_ctx.binding_count >= SCRIPT_U32_ONE + SCRIPT_U32_ONE);

    const ScriptBinding *b = NULL;
    TEST_CHECK_OK(ctx, script_context_find_binding(&script_ctx, "math_vec3_add", &b));
    TEST_CHECK_TRUE(ctx, b != NULL);

    TEST_CHECK_OK(ctx, script_context_find_binding(&script_ctx, "engine_log", &b));
    TEST_CHECK_TRUE(ctx, b != NULL);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static void test_script_bindings_invalid_arguments(TestCaseContext *ctx)
{
    ScriptContext script_ctx;
    TEST_CHECK_OK(ctx, script_context_init(&script_ctx, ctx->allocator, SCRIPT_LANG_LUA_54));

    TEST_CHECK_RESULT(ctx, script_bindings_register_all(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_binding_math_vec3_add(NULL, NULL, sizeof(ScriptVec3BinaryArgs), NULL, sizeof(Vec3)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_binding_math_vec3_dot(NULL, NULL, sizeof(ScriptVec3BinaryArgs), NULL, sizeof(float)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, script_binding_engine_log(NULL, NULL, SCRIPT_SIZE_ZERO, NULL, SCRIPT_SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, script_context_cleanup(&script_ctx));
}

static const TestCaseDesc k_script_bindings_cases[] = {
    {TEST_CASE_SCRIPT_BIND_MATH, test_script_bindings_math_vec3},
    {TEST_CASE_SCRIPT_BIND_LOG, test_script_bindings_engine_log},
    {TEST_CASE_SCRIPT_BIND_ALL, test_script_bindings_register_all},
    {TEST_CASE_SCRIPT_BIND_INVALID, test_script_bindings_invalid_arguments}
};

void test_script_bindings_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)SCRIPT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_SCRIPT_BINDINGS_SUITE_NAME;
    suite.cases = k_script_bindings_cases;
    suite.case_count = sizeof(k_script_bindings_cases) / sizeof(k_script_bindings_cases[SCRIPT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
