#include "game/test_fps_gpu_lighting.h"
#include "game/test_fps_gpu_lighting_defs.h"
#include "core/core_defs.h"
#include "game/fps_gpu_lighting.h"
#include "game/fps_gpu_material.h"
#include "game/fps_ceiling_light.h"
#include "game/test_fps_gpu_fixture.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"

static void test_lighting(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    FpsGame *game = NULL;
    FpsGpuView *view = NULL;
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fps_ceiling_light_break(&game->room_lights, U32_ZERO));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snapshot));
    RhiRenderPassDesc desc = {.color_attachment_count = U32_ONE};
    desc.color_attachments[INDEX_FIRST].texture = fixture.backend.swapchain_texture;
    TEST_CHECK_OK(context, rhi_cmd_begin_render_pass(&view->commands, &desc));
    TEST_CHECK_OK(context, fps_gpu_lighting_prepare(view, &snapshot));
    TEST_CHECK_FLOAT_NEAR(context, view->lighting_uniforms.room_min[U32_ZERO].w, FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, view->lighting_uniforms.room_min[U32_ONE].w, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, view->player_illumination, FPS_F32_ZERO, MATH_EPSILON_F32);
    Vec4 tint = fps_gpu_material_tint(view, FPS_GPU_WHITE_PIXEL);
    TEST_CHECK_FLOAT_NEAR(context, tint.x + tint.y + tint.z, FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_gpu_lighting_draw_fixtures(view, &snapshot));
    TEST_CHECK_FALSE(context, view->lamp_emissive);
    TEST_CHECK_OK(context, rhi_cmd_end_render_pass(&view->commands));
    TEST_CHECK_RESULT(context, fps_gpu_lighting_create(NULL, &fixture.vfs), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_lighting_prepare(view, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_lighting_draw_fixtures(NULL, &snapshot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(game));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_lighting_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_LIGHTING_CASE, test_lighting}};
    static const TestSuiteDesc suite = {TEST_GPU_LIGHTING_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
