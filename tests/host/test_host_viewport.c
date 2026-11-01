#include "host/test_host_viewport.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_viewport.h"
#include "host/test_host_viewport_defs.h"

static void test_host_viewport_lifecycle_and_render(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    HostViewport *vp = NULL;
    res = host_viewport_create(host, HOST_VIEW_SCENE, TEST_VIEWPORT_W, TEST_VIEWPORT_H, &vp);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, vp);
    TEST_CHECK_U32_EQ(ctx, host_viewport_get_width(vp), TEST_VIEWPORT_W);
    TEST_CHECK_U32_EQ(ctx, host_viewport_get_height(vp), TEST_VIEWPORT_H);

    res = host_viewport_pan(vp, TEST_VIEWPORT_PAN_X, TEST_VIEWPORT_PAN_Y);
    TEST_CHECK_OK(ctx, res);

    res = host_viewport_zoom(vp, TEST_VIEWPORT_ZOOM);
    TEST_CHECK_OK(ctx, res);

    res = host_viewport_set_camera(vp, TEST_VIEWPORT_PAN_X, TEST_VIEWPORT_PAN_Y, TEST_VIEWPORT_ZOOM);
    TEST_CHECK_OK(ctx, res);

    HostFrame frame = {0};
    res = host_viewport_render(vp, &frame);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, frame.pixels);
    TEST_CHECK_U32_EQ(ctx, frame.width, TEST_VIEWPORT_W);
    TEST_CHECK_U32_EQ(ctx, frame.height, TEST_VIEWPORT_H);

    res = host_viewport_resize(vp, TEST_VIEWPORT_RESIZE_W, TEST_VIEWPORT_RESIZE_H);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, host_viewport_get_width(vp), TEST_VIEWPORT_RESIZE_W);
    TEST_CHECK_U32_EQ(ctx, host_viewport_get_height(vp), TEST_VIEWPORT_RESIZE_H);

    res = host_viewport_destroy(vp);
    TEST_CHECK_OK(ctx, res);

    HostViewport *game_vp = NULL;
    res = host_viewport_create(host, HOST_VIEW_GAME, TEST_VIEWPORT_W, TEST_VIEWPORT_H, &game_vp);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, game_vp);
    host_viewport_update_camera_follow(game_vp, TEST_VIEWPORT_DT);
    HostFrame game_frame = {0};
    res = host_viewport_render(game_vp, &game_frame);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, game_frame.pixels);
    res = host_viewport_destroy(game_vp);
    TEST_CHECK_OK(ctx, res);

    host_set_dungeon_mode(host, false);
    HostViewport *ecs_game_vp = NULL;
    res = host_viewport_create(host, HOST_VIEW_GAME, TEST_VIEWPORT_W, TEST_VIEWPORT_H, &ecs_game_vp);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, ecs_game_vp);
    HostFrame ecs_frame = {0};
    res = host_viewport_render(ecs_game_vp, &ecs_frame);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, ecs_frame.pixels);
    res = host_viewport_destroy(ecs_game_vp);
    TEST_CHECK_OK(ctx, res);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_viewport_invalid_args(TestCaseContext *ctx)
{
    HostViewport *vp = NULL;
    EngineResult res = host_viewport_create(NULL, HOST_VIEW_SCENE, TEST_VIEWPORT_W, TEST_VIEWPORT_H, &vp);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_viewport_create(NULL, HOST_VIEW_SCENE, 0U, 0U, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    host_viewport_update_camera_follow(NULL, TEST_VIEWPORT_DT);

    res = host_viewport_destroy(NULL);
    TEST_CHECK_OK(ctx, res);

    res = host_viewport_resize(NULL, TEST_VIEWPORT_W, TEST_VIEWPORT_H);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    HostFrame frame = {0};
    res = host_viewport_render(NULL, &frame);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_viewport_pan(NULL, 0.0f, 0.0f);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_viewport_zoom(NULL, 1.0f);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_U32_EQ(ctx, host_viewport_get_width(NULL), HOST_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, host_viewport_get_height(NULL), HOST_U32_ZERO);
}

static const TestCaseDesc HOST_VIEWPORT_TEST_CASES[] = {
    { TEST_CASE_HOST_VIEWPORT_LIFECYCLE, test_host_viewport_lifecycle_and_render },
    { TEST_CASE_HOST_VIEWPORT_INVALID_ARGS, test_host_viewport_invalid_args }
};

void test_host_viewport_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_VIEWPORT_SUITE_NAME,
        .cases = HOST_VIEWPORT_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_VIEWPORT_TEST_CASES) / sizeof(HOST_VIEWPORT_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
