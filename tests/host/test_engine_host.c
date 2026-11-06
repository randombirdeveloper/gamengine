#include "host/test_engine_host.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_internal.h"
#include "host/test_engine_host_defs.h"
#include "memory/failing_allocator.h"

static void test_host_lifecycle_and_tick(TestCaseContext *ctx)
{
    TEST_CHECK_U32_EQ(ctx, host_abi_version(), HOST_ABI_VERSION);

    HostConfig config = {0};
    config.is_headless = true;
    config.viewport_width = HOST_DEFAULT_WIDTH;
    config.viewport_height = HOST_DEFAULT_HEIGHT;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);
    TEST_CHECK_TRUE(ctx, host_is_initialized(host));

    TEST_CHECK_NOT_NULL(ctx, host_internal_get_ecs_world(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_scene_manager(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_history(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_bootstrap(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_subsystems(host));

    HostMetrics metrics = {0};
    TEST_CHECK_OK(ctx, host_metrics_read(host, &metrics));

    uint64_t changes = HOST_CHANGE_NONE;
    TEST_CHECK_OK(ctx, host_change_poll(host, &changes));

    HostInputEvent ev = {
        .kind = HOST_INPUT_EVENT_KEY_DOWN,
        .scancode = TEST_HOST_U32_ONE
    };
    TEST_CHECK_OK(ctx, host_input_submit(host, &ev));
    TEST_CHECK_NULL(ctx, host_get_game_instance(host));
    TEST_CHECK_FALSE(ctx, host_is_game_mode(host));
    host_set_game_mode(host, true);
    TEST_CHECK_TRUE(ctx, host_is_game_mode(host));
    host_set_game_mode(host, false);
    TEST_CHECK_FALSE(ctx, host_is_game_mode(host));

    host_input_key(host, TEST_HOST_U32_ONE, true);
    TEST_CHECK_TRUE(ctx, host_is_key_down(host, TEST_HOST_U32_ONE));
    host_input_key(host, TEST_HOST_U32_ONE, false);
    TEST_CHECK_FALSE(ctx, host_is_key_down(host, TEST_HOST_U32_ONE));
    TEST_CHECK_TRUE(ctx, host_get_frame_arena_capacity(host) > HOST_U64_ZERO);
    TEST_CHECK_U64_EQ(ctx, host_get_frame_arena_used(host), HOST_U64_ZERO);
    TEST_CHECK_U32_EQ(ctx, host_get_physics_body_count(host), HOST_U32_ZERO);

    res = host_tick(host, TEST_HOST_TICK_DELTA);
    TEST_CHECK_OK(ctx, res);
    res = host_tick(host, TEST_HOST_TICK_DELTA);
    TEST_CHECK_OK(ctx, res);
    res = host_tick(host, TEST_HOST_TICK_DELTA);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_U64_EQ(ctx, host_get_tick_count(host), TEST_HOST_TICK_COUNT_EXPECTED);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_invalid_args(TestCaseContext *ctx)
{
    EngineResult res = host_create(NULL, ctx->allocator, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_tick(NULL, TEST_HOST_TICK_DELTA);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_destroy(NULL);
    TEST_CHECK_OK(ctx, res);

    HostConfig config = {0};
    config.is_headless = true;
    EngineHost *host = NULL;
    res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);

    float neg_delta = -TEST_HOST_TICK_DELTA;
    res = host_tick(host, neg_delta);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_oom(TestCaseContext *ctx)
{
    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    EngineResult res = failing_allocator_init(
        &failer,
        ctx->allocator,
        TEST_HOST_OOM_COUNT,
        false,
        &fail_alloc);
    TEST_CHECK_OK(ctx, res);

    HostConfig config = {0};
    config.is_headless = true;
    EngineHost *host = NULL;
    res = host_create(&config, fail_alloc, &host);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_NULL(ctx, host);
}

static const TestCaseDesc HOST_TEST_CASES[] = {
    { TEST_CASE_HOST_LIFECYCLE, test_host_lifecycle_and_tick },
    { TEST_CASE_HOST_INVALID_ARGS, test_host_invalid_args },
    { TEST_CASE_HOST_OOM, test_host_oom }
};

void test_engine_host_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_ENGINE_HOST_SUITE_NAME,
        .cases = HOST_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_TEST_CASES) / sizeof(HOST_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
