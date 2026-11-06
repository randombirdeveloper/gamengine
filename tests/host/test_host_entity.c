#include "host/test_host_entity.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_entity.h"
#include "host/test_host_entity_defs.h"

static void test_host_entity_spawn_and_transform(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    uint64_t handle = HOST_U64_ZERO;
    res = host_entity_create(host, &handle);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, handle != HOST_U64_ZERO);
    TEST_CHECK_TRUE(ctx, host_entity_is_alive(host, handle));

    HostTransformData tf = {0};
    tf.pos_x = TEST_ENTITY_POS_X;
    tf.pos_y = TEST_ENTITY_POS_Y;
    tf.pos_z = TEST_ENTITY_POS_Z;
    tf.rot_w = TEST_ENTITY_ROT_W;
    tf.scale_x = TEST_ENTITY_SCALE_X;
    tf.scale_y = TEST_ENTITY_SCALE_Y;
    tf.scale_z = TEST_ENTITY_SCALE_Z;

    res = host_entity_set_transform(host, handle, &tf);
    TEST_CHECK_OK(ctx, res);

    HostTransformData out_tf = {0};
    res = host_entity_get_transform(host, handle, &out_tf);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, out_tf.pos_x, TEST_ENTITY_POS_X, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, out_tf.pos_y, TEST_ENTITY_POS_Y, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, out_tf.pos_z, TEST_ENTITY_POS_Z, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, out_tf.scale_x, TEST_ENTITY_SCALE_X, 0.001f);

    uint64_t dup_handle = HOST_U64_ZERO;
    res = host_entity_duplicate(host, handle, &dup_handle);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, dup_handle != HOST_U64_ZERO);
    TEST_CHECK_TRUE(ctx, dup_handle != handle);
    TEST_CHECK_TRUE(ctx, host_entity_is_alive(host, dup_handle));

    res = host_entity_reparent(host, dup_handle, handle);
    TEST_CHECK_OK(ctx, res);

    res = host_entity_reparent(host, dup_handle, HOST_U64_ZERO);
    TEST_CHECK_OK(ctx, res);

    res = host_entity_destroy(host, dup_handle);
    TEST_CHECK_OK(ctx, res);

    uint64_t handles[TEST_ENTITY_MAX_QUERY];
    uint32_t count = HOST_U32_ZERO;
    res = host_entity_get_all(host, handles, TEST_ENTITY_MAX_QUERY, &count);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, count, HOST_U32_ONE);
    TEST_CHECK_U64_EQ(ctx, handles[0], handle);

    res = host_entity_destroy(host, handle);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, host_entity_is_alive(host, handle));

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_entity_invalid_args(TestCaseContext *ctx)
{
    uint64_t handle = HOST_U64_ZERO;
    EngineResult res = host_entity_create(NULL, &handle);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_create(NULL, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_destroy(NULL, handle);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_duplicate(NULL, handle, &handle);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_reparent(NULL, handle, handle);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, host_entity_is_alive(NULL, handle));

    HostTransformData tf = {0};
    res = host_entity_get_transform(NULL, handle, &tf);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_set_transform(NULL, handle, &tf);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint32_t count = HOST_U32_ZERO;
    res = host_entity_get_all(NULL, NULL, HOST_U32_ZERO, &count);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_entity_get_all(NULL, NULL, HOST_U32_ZERO, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc HOST_ENTITY_TEST_CASES[] = {
    { TEST_CASE_HOST_ENTITY_SPAWN_AND_TRANSFORM, test_host_entity_spawn_and_transform },
    { TEST_CASE_HOST_ENTITY_INVALID_ARGS, test_host_entity_invalid_args }
};

void test_host_entity_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_ENTITY_SUITE_NAME,
        .cases = HOST_ENTITY_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_ENTITY_TEST_CASES) / sizeof(HOST_ENTITY_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
