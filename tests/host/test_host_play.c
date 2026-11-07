#include "host/test_host_play.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_entity.h"
#include "host/host_play.h"
#include "host/test_host_play_defs.h"

static void test_host_play_lifecycle(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    HostPickResult pick_res = {0};
    uint64_t spawned_id = HOST_U64_ZERO;
    TEST_CHECK_OK(ctx, host_entity_create(host, &spawned_id));
    TEST_CHECK_OK(
        ctx,
        host_pick(
            host,
            TEST_HOST_PICK_CENTER_XY,
            TEST_HOST_PICK_CENTER_XY,
            TEST_HOST_PICK_VIEW_SIZE,
            TEST_HOST_PICK_VIEW_SIZE,
            &pick_res));
    TEST_CHECK_TRUE(ctx, pick_res.has_hit);
    TEST_CHECK_U64_EQ(ctx, pick_res.hit_entity, spawned_id);
    TEST_CHECK_OK(
        ctx,
        host_pick(
            host,
            TEST_HOST_PICK_CORNER_XY,
            TEST_HOST_PICK_CORNER_XY,
            TEST_HOST_PICK_VIEW_SIZE,
            TEST_HOST_PICK_VIEW_SIZE,
            &pick_res));
    TEST_CHECK_FALSE(ctx, pick_res.has_hit);

    TEST_CHECK_U32_EQ(ctx, (uint32_t)host_play_get_state(host), (uint32_t)HOST_PLAY_STOPPED);
    TEST_CHECK_FALSE(ctx, host_play_is_playing(host));

    res = host_play_start(host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)host_play_get_state(host), (uint32_t)HOST_PLAY_PLAYING);
    TEST_CHECK_TRUE(ctx, host_play_is_playing(host));

    uint64_t ticks_before = host_get_tick_count(host);
    res = host_play_step(host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U64_EQ(ctx, host_get_tick_count(host), ticks_before + HOST_U64_ONE);

    res = host_play_pause(host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)host_play_get_state(host), (uint32_t)HOST_PLAY_PAUSED);
    TEST_CHECK_FALSE(ctx, host_play_is_playing(host));

    res = host_play_stop(host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)host_play_get_state(host), (uint32_t)HOST_PLAY_STOPPED);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_play_invalid_args(TestCaseContext *ctx)
{
    EngineResult res = host_play_start(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_play_pause(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_play_step(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_play_stop(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_U32_EQ(ctx, (uint32_t)host_play_get_state(NULL), (uint32_t)HOST_PLAY_STOPPED);
    TEST_CHECK_FALSE(ctx, host_play_is_playing(NULL));
}

static const TestCaseDesc HOST_PLAY_TEST_CASES[] = {
    { TEST_CASE_HOST_PLAY_LIFECYCLE, test_host_play_lifecycle },
    { TEST_CASE_HOST_PLAY_INVALID_ARGS, test_host_play_invalid_args }
};

void test_host_play_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_PLAY_SUITE_NAME,
        .cases = HOST_PLAY_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_PLAY_TEST_CASES) / sizeof(HOST_PLAY_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
