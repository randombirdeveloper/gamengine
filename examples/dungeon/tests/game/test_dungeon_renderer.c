#include "game/test_dungeon_renderer.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_renderer.h"
#include "game/test_dungeon_renderer_defs.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void test_dungeon_renderer_nominal(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiTextureHandle color_tex = {0};

    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pipe_desc = {.topology = RHI_PRIMITIVE_TOPOLOGY_LINE_LIST};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_RENDERER_VIEWPORT_W,
        .height = TEST_RENDERER_VIEWPORT_H,
        .layer_count = DUNGEON_U32_ONE,
        .mip_levels = DUNGEON_U32_ONE,
        .sample_count = DUNGEON_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &color_tex));

    Debug2DPassDesc pass_desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .max_lines = TEST_RENDERER_MAX_LINES};
    Debug2DPass debug_pass = {0};
    TEST_CHECK_OK(ctx, debug_2d_pass_init(&debug_pass, ctx->allocator, &device, &pass_desc));

    DungeonRenderer renderer = {0};
    TEST_CHECK_OK(ctx, dungeon_renderer_init(&renderer, ctx->allocator));

    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_RENDERER_SEED, &game));

    TEST_CHECK_OK(ctx, dungeon_renderer_draw(&renderer, game, &debug_pass, TEST_RENDERER_DELTA_TIME));
    TEST_CHECK_TRUE(ctx, dungeon_renderer_get_primitive_count(&renderer) > DUNGEON_U32_ZERO);

    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
    TEST_CHECK_OK(ctx, dungeon_renderer_cleanup(&renderer));
    TEST_CHECK_OK(ctx, debug_2d_pass_cleanup(&debug_pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static void test_dungeon_renderer_invalid_args(TestCaseContext *ctx)
{
    DungeonRenderer renderer = {0};
    DungeonGame *game = NULL;
    Debug2DPass pass = {0};

    TEST_CHECK_RESULT(ctx, dungeon_renderer_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_renderer_init(&renderer, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_renderer_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_renderer_draw(NULL, game, &pass, TEST_RENDERER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_renderer_draw(&renderer, NULL, &pass, TEST_RENDERER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_renderer_draw(&renderer, game, NULL, TEST_RENDERER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, dungeon_renderer_get_primitive_count(NULL), DUNGEON_U32_ZERO);
}

static const TestCaseDesc k_dungeon_renderer_cases[] = {
    {TEST_CASE_DUNGEON_RENDERER_NOMINAL, test_dungeon_renderer_nominal},
    {TEST_CASE_DUNGEON_RENDERER_INVALID_ARGS, test_dungeon_renderer_invalid_args}};

void test_dungeon_renderer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_RENDERER_SUITE_NAME;
    suite.cases = k_dungeon_renderer_cases;
    suite.case_count = sizeof(k_dungeon_renderer_cases) / sizeof(k_dungeon_renderer_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
