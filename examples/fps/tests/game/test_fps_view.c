#include "game/test_fps_view.h"
#include "fixtures/fixture_fps_game.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_view.h"
#include "game/fps_view_hud.h"
#include "game/fps_view_raster.h"
#include "game/test_fps_view_defs.h"

static EngineResult view_oom_operation(Allocator *allocator, void *user_data)
{
    (void)user_data;
    FpsView *view = NULL;
    EngineResult status = fps_view_create(allocator, TEST_FPS_VIEW_WIDTH, TEST_FPS_VIEW_HEIGHT, &view);
    if (status == ENGINE_RESULT_OK) {
        status = fps_view_destroy(view);
    }
    return status;
}

static uint64_t hash_pixels(const uint32_t *pixels, uint32_t count)
{
    uint64_t h = U64_ZERO;
    uint64_t mult = (uint64_t)TEST_FPS_VIEW_ENEMY_MAX_HP + U64_ONE;
    for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
        h = (h * mult) ^ (uint64_t)pixels[i];
    }
    return h;
}

static void test_fps_view_lifecycle_and_render_case(TestCaseContext *ctx)
{
    FpsView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;

    TEST_CHECK_OK(ctx, fps_view_create(ctx->allocator, TEST_FPS_VIEW_WIDTH, TEST_FPS_VIEW_HEIGHT, &view));
    TEST_CHECK_NOT_NULL(ctx, view);
    TEST_CHECK_U32_EQ(ctx, fps_view_get_width(view), TEST_FPS_VIEW_WIDTH);
    TEST_CHECK_U32_EQ(ctx, fps_view_get_height(view), TEST_FPS_VIEW_HEIGHT);
    TEST_CHECK_NOT_NULL(ctx, fps_view_get_pixel_buffer(view));
    TEST_CHECK_NOT_NULL(ctx, fps_view_get_pixels_mut(view));

    uint32_t total_px = TEST_FPS_VIEW_WIDTH * TEST_FPS_VIEW_HEIGHT;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &source));
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(ctx, fps_view_render(view, game, NULL, TEST_FPS_VIEW_DELTA));
    uint64_t base_hash = hash_pixels(fps_view_get_pixel_buffer(view), total_px);

    Vec3 front_pos = source->player.position;
    front_pos.z += FPS_VIEW_F32_TWO;
    TEST_CHECK_OK(ctx, fps_build_wall_spawn(&source->build_walls, front_pos, FPS_VIEW_F32_ZERO, NULL));
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(ctx, fps_view_render(view, game, NULL, TEST_FPS_VIEW_DELTA));
    uint64_t wall_hash = hash_pixels(fps_view_get_pixel_buffer(view), total_px);
    TEST_CHECK_TRUE(ctx, wall_hash != base_hash);

    Vec3 smoke_pos = source->player.position;
    smoke_pos.x -= FPS_VIEW_F32_TWO;
    smoke_pos.z += FPS_VIEW_F32_TWO;
    smoke_pos.y += FPS_VIEW_F32_ONE;
    TEST_CHECK_OK(ctx, fps_throwables_spawn_smoke(&source->throwables, smoke_pos, FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE));
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(ctx, fps_view_render(view, game, NULL, TEST_FPS_VIEW_DELTA));
    uint64_t smoke_hash = hash_pixels(fps_view_get_pixel_buffer(view), total_px);
    TEST_CHECK_TRUE(ctx, smoke_hash != wall_hash);

    TEST_CHECK_OK(ctx, fps_view_destroy(view));
    TEST_CHECK_OK(ctx, fps_game_destroy(source));
}

static void test_fps_view_guards_case(TestCaseContext *ctx)
{
    FpsView *view = NULL;
    TEST_CHECK_RESULT(ctx, fps_view_create(NULL, TEST_FPS_VIEW_WIDTH, TEST_FPS_VIEW_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_create(ctx->allocator, TEST_FPS_VIEW_WIDTH, TEST_FPS_VIEW_HEIGHT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_create(ctx->allocator, U32_ZERO, TEST_FPS_VIEW_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_create(ctx->allocator, TEST_FPS_VIEW_WIDTH, U32_ZERO, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_render(NULL, NULL, NULL, TEST_FPS_VIEW_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, fps_view_get_pixel_buffer(NULL));
    TEST_CHECK_NULL(ctx, fps_view_get_pixels_mut(NULL));
    TEST_CHECK_U32_EQ(ctx, fps_view_get_width(NULL), U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, fps_view_get_height(NULL), U32_ZERO);
}

static void test_fps_view_raster_and_hud_case(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_FPS_VIEW_TEST_PIXELS] = {0};
    float depth[TEST_FPS_VIEW_TEST_PIXELS] = {0};
    fps_view_raster_clear(pixels, depth, TEST_FPS_VIEW_TEST_DIM, TEST_FPS_VIEW_TEST_DIM, FPS_VIEW_F32_ZERO);
    TEST_CHECK_TRUE(ctx, pixels[INDEX_FIRST] != U32_ZERO);

    FpsViewCamera cam = {0};
    cam.position = vec3_zero();
    cam.width = TEST_FPS_VIEW_TEST_DIM;
    cam.height = TEST_FPS_VIEW_TEST_DIM;
    cam.focal_length = TEST_FPS_VIEW_FOCAL;
    cam.aspect_ratio = FPS_VIEW_F32_ONE;
    cam.fov_degrees = TEST_FPS_VIEW_FOV;

    Vec3 p = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, TEST_FPS_VIEW_SAMPLE_POS_Z};
    FpsViewProjVertex v = fps_view_raster_project(&cam, p);
    TEST_CHECK_TRUE(ctx, v.valid);

    Vec3 box_c = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, TEST_FPS_VIEW_BOX_POS_Z};
    Vec3 box_s = {FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE};
    fps_view_raster_draw_box(pixels, depth, &cam, box_c, box_s, TEST_FPS_VIEW_COLOR_SAMPLE);
    fps_view_raster_draw_shadow(pixels, depth, &cam, box_c, FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE);

    fps_view_hud_draw_crosshair(pixels, TEST_FPS_VIEW_TEST_DIM, TEST_FPS_VIEW_TEST_DIM, true);
    fps_view_hud_draw_crosshair(pixels, TEST_FPS_VIEW_TEST_DIM, TEST_FPS_VIEW_TEST_DIM, false);
    fps_view_hud_draw_banner(pixels, TEST_FPS_VIEW_TEST_DIM, TEST_FPS_VIEW_TEST_DIM, true, false, NULL);
    fps_view_hud_draw_banner(pixels, TEST_FPS_VIEW_TEST_DIM, TEST_FPS_VIEW_TEST_DIM, false, true, NULL);
    fps_view_hud_draw_enemy_health(pixels, depth, &cam, box_c, TEST_FPS_VIEW_ENEMY_HP, TEST_FPS_VIEW_ENEMY_MAX_HP);
}

static void test_fps_view_oom_sweep_case(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, view_oom_operation, NULL, TEST_FPS_VIEW_OOM_MAX_CALLS);
}

static const TestCaseDesc k_fps_view_cases[] = {
    {TEST_CASE_VIEW_LIFECYCLE, test_fps_view_lifecycle_and_render_case},
    {TEST_CASE_VIEW_GUARDS, test_fps_view_guards_case},
    {TEST_CASE_VIEW_RASTER_HUD, test_fps_view_raster_and_hud_case},
    {TEST_CASE_VIEW_OOM, test_fps_view_oom_sweep_case}
};

static const TestSuiteDesc k_fps_view_suite = {
    TEST_FPS_VIEW_SUITE_NAME,
    k_fps_view_cases,
    sizeof(k_fps_view_cases) / sizeof(k_fps_view_cases[INDEX_FIRST])
};

void test_fps_view_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_view_suite);
}
