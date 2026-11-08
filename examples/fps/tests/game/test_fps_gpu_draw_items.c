#include "game/test_fps_gpu_draw_items.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_draw_items.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_gpu_draw_items_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"

static void test_items(TestCaseContext *context)
{
    FpsGpuView view = {0};
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fps_gpu_draw_items(&view, &snapshot));
    TEST_CHECK_RESULT(context, fps_gpu_draw_items(NULL, &snapshot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_draw_items(&view, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *gpu_view = NULL;
    FpsGame *source = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, &snapshot));
    TEST_CHECK_FALSE(context, snapshot.is_carrying_cube);
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &gpu_view));
    TEST_CHECK_OK(context, fps_gpu_assets_resize(gpu_view, TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION));
    RhiRenderPassDesc desc = {0};
    desc.color_attachment_count = U32_ONE;
    desc.color_attachments[INDEX_FIRST].texture = fixture.backend.swapchain_texture;
    TEST_CHECK_OK(context, rhi_cmd_begin_render_pass(&gpu_view->commands, &desc));
    uint32_t before_no_cube = gpu_view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_items(gpu_view, &snapshot));
    uint32_t cmds_no_cube = gpu_view->commands.command_count - before_no_cube;

    source->throwables.inventory[FPS_THROWABLE_KIND_ROCK] = U32_ONE;
    Vec3 wall_pos = source->player.position;
    wall_pos.z += FPS_F32_TWO;
    TEST_CHECK_OK(context, fps_build_wall_spawn(&source->build_walls, wall_pos, FPS_F32_ZERO, NULL));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, &snapshot));
    TEST_CHECK_TRUE(context, snapshot.is_carrying_cube);
    uint32_t before_with_cube = gpu_view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_items(gpu_view, &snapshot));
    uint32_t cmds_with_cube = gpu_view->commands.command_count - before_with_cube;
    TEST_CHECK_TRUE(context, cmds_with_cube > cmds_no_cube);
    snapshot.is_carrying_cube = false;
    snapshot.throwables.inventory[FPS_THROWABLE_KIND_ROCK] = U32_ZERO;
    for (uint32_t index = U32_ONE; index < FPS_BUILD_WALL_CAPACITY; index += U32_ONE) {
        TEST_CHECK_OK(context, fps_build_wall_spawn(&snapshot.build_walls, wall_pos, FPS_F32_ZERO, NULL));
    }
    for (uint32_t index = U32_ZERO; index < FPS_BUILD_WALL_CAPACITY; index += U32_ONE) {
        TEST_CHECK_OK(context, fps_build_wall_apply_damage(&snapshot.build_walls, index, TEST_TACTICAL_DAMAGE, NULL));
    }
    TEST_CHECK_OK(context, fps_gpu_draw_items(gpu_view, &snapshot));
    TEST_CHECK_OK(context, rhi_cmd_end_render_pass(&gpu_view->commands));
    TEST_CHECK_OK(context, fps_gpu_view_destroy(gpu_view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_draw_items_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_DRAW_ITEMS_CASE, test_items}};
    TestSuiteDesc suite = {TEST_GPU_DRAW_ITEMS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
