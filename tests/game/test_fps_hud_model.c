#include "game/test_fps_hud_model.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_hud_model.h"
#include "game/fps_monster_defs.h"
#include "game/fps_render_settings.h"
#include "game/test_fps_hud_model_defs.h"

static void test_projects_visible_enemy(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->monster_count = FPS_U32_ONE;
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_HUD_FRONT_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));
    game->monsters[FPS_U32_ZERO].health = TEST_FPS_HUD_MONSTER_HP;
    game->monsters[FPS_U32_ZERO].max_health = TEST_FPS_HUD_MONSTER_MAX_HP;

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(game, &snapshot));
    FpsRenderSettings settings = {
        .fov_degrees = TEST_FPS_HUD_FOV_DEG,
        .near_plane = TEST_FPS_HUD_NEAR_PLANE,
        .far_plane = TEST_FPS_HUD_FAR_PLANE
    };

    float aspect = (float)TEST_FPS_HUD_SCREEN_W / (float)TEST_FPS_HUD_SCREEN_H;
    Mat4 vp = fps_gpu_camera_matrix(&snapshot.player, aspect, &settings);
    FpsHudModel model = {0};
    FpsHudModelRequest req = {
        .snapshot = &snapshot, .view_projection = vp, .screen_width = TEST_FPS_HUD_SCREEN_W,
        .screen_height = TEST_FPS_HUD_SCREEN_H, .delta_time = FPS_F32_ZERO
    };
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ONE);
    TEST_CHECK_TRUE(ctx, model.enemy_bars[FPS_U32_ZERO].is_visible);
    TEST_CHECK_TRUE(ctx, model.enemy_bars[FPS_U32_ZERO].bar_width > FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, model.enemy_bars[FPS_U32_ZERO].fill_width > FPS_F32_ZERO);
    float expected_fill = model.enemy_bars[FPS_U32_ZERO].bar_width * FPS_F32_HALF;
    TEST_CHECK_TRUE(ctx, fabsf(model.enemy_bars[FPS_U32_ZERO].fill_width - expected_fill) < FPS_F32_ONE);
    float zombie_y = model.enemy_bars[FPS_U32_ZERO].screen_y;
    snapshot.monsters[FPS_U32_ZERO].monster_kind = FPS_MONSTER_TANK;
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ONE);
    TEST_CHECK_TRUE(ctx, model.enemy_bars[FPS_U32_ZERO].screen_y < zombie_y);
    snapshot.monsters[FPS_U32_ZERO].monster_kind = FPS_MONSTER_CRAWLER;
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ONE);
    TEST_CHECK_TRUE(ctx, model.enemy_bars[FPS_U32_ZERO].screen_y > zombie_y);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_occluded_behind_wall(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_HUD_COVER_PLAYER_Z);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->monster_count = FPS_U32_ONE;
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_HUD_COVER_TARGET_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));
    game->hospital.doors[FPS_U32_ZERO].is_open = false;

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(game, &snapshot));
    FpsRenderSettings settings = {
        .fov_degrees = TEST_FPS_HUD_FOV_DEG,
        .near_plane = TEST_FPS_HUD_NEAR_PLANE,
        .far_plane = TEST_FPS_HUD_FAR_PLANE
    };

    float aspect = (float)TEST_FPS_HUD_SCREEN_W / (float)TEST_FPS_HUD_SCREEN_H;
    Mat4 vp = fps_gpu_camera_matrix(&snapshot.player, aspect, &settings);
    FpsHudModel model = {0};
    FpsHudModelRequest req = {
        .snapshot = &snapshot, .view_projection = vp, .screen_width = TEST_FPS_HUD_SCREEN_W,
        .screen_height = TEST_FPS_HUD_SCREEN_H, .delta_time = FPS_F32_ZERO
    };
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_target_behind_camera(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->monster_count = FPS_U32_ONE;
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_HUD_BEHIND_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(game, &snapshot));
    FpsRenderSettings settings = {
        .fov_degrees = TEST_FPS_HUD_FOV_DEG,
        .near_plane = TEST_FPS_HUD_NEAR_PLANE,
        .far_plane = TEST_FPS_HUD_FAR_PLANE
    };

    float aspect = (float)TEST_FPS_HUD_SCREEN_W / (float)TEST_FPS_HUD_SCREEN_H;
    Mat4 vp = fps_gpu_camera_matrix(&snapshot.player, aspect, &settings);
    FpsHudModel model = {0};
    FpsHudModelRequest req = {
        .snapshot = &snapshot, .view_projection = vp, .screen_width = TEST_FPS_HUD_SCREEN_W,
        .screen_height = TEST_FPS_HUD_SCREEN_H, .delta_time = FPS_F32_ZERO
    };
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_zero_max_health_guard(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    game->monster_count = FPS_U32_ONE;
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_HUD_FRONT_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));
    game->monsters[FPS_U32_ZERO].max_health = FPS_U32_ZERO;

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(game, &snapshot));
    FpsRenderSettings settings = {
        .fov_degrees = TEST_FPS_HUD_FOV_DEG,
        .near_plane = TEST_FPS_HUD_NEAR_PLANE,
        .far_plane = TEST_FPS_HUD_FAR_PLANE
    };

    float aspect = (float)TEST_FPS_HUD_SCREEN_W / (float)TEST_FPS_HUD_SCREEN_H;
    Mat4 vp = fps_gpu_camera_matrix(&snapshot.player, aspect, &settings);
    FpsHudModel model = {0};
    FpsHudModelRequest req = {
        .snapshot = &snapshot, .view_projection = vp, .screen_width = TEST_FPS_HUD_SCREEN_W,
        .screen_height = TEST_FPS_HUD_SCREEN_H, .delta_time = FPS_F32_ZERO
    };
    TEST_CHECK_OK(ctx, fps_hud_model_build(&req, &model));
    TEST_CHECK_U32_EQ(ctx, model.enemy_bar_count, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_hit_marker_and_damage_feed(TestCaseContext *ctx)
{
    FpsHudModel model = {0};
    TEST_CHECK_OK(ctx, fps_hud_model_init(&model));
    TEST_CHECK_TRUE(ctx, !model.crosshair_hit_marker);
    TEST_CHECK_U32_EQ(ctx, model.recent_damage_number, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_hud_model_feed_damage(&model, TEST_FPS_HUD_DMG));
    TEST_CHECK_TRUE(ctx, model.crosshair_hit_marker);
    TEST_CHECK_U32_EQ(ctx, model.recent_damage_number, TEST_FPS_HUD_DMG);

    TEST_CHECK_OK(ctx, fps_hud_model_update_timers(&model, TEST_FPS_HUD_TICK_DT));
    TEST_CHECK_TRUE(ctx, model.crosshair_hit_marker);
    TEST_CHECK_U32_EQ(ctx, model.recent_damage_number, TEST_FPS_HUD_DMG);

    TEST_CHECK_OK(ctx, fps_hud_model_update_timers(&model, TEST_FPS_HUD_EXPIRE_DT));
    TEST_CHECK_TRUE(ctx, !model.crosshair_hit_marker);
    TEST_CHECK_U32_EQ(ctx, model.recent_damage_number, FPS_U32_ZERO);
}

static void test_hud_model_invalid_args(TestCaseContext *ctx)
{
    FpsHudModel model = {0};
    TEST_CHECK_RESULT(ctx, fps_hud_model_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_model_feed_damage(NULL, TEST_FPS_HUD_DMG), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_model_update_timers(NULL, TEST_FPS_HUD_TICK_DT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_model_update_timers(&model, -TEST_FPS_HUD_TICK_DT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_model_build(NULL, &model), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_hud_model_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_HUD_CASE_PROJECT, test_projects_visible_enemy},
        {TEST_FPS_HUD_CASE_OCCLUDED, test_occluded_behind_wall},
        {TEST_FPS_HUD_CASE_BEHIND, test_target_behind_camera},
        {TEST_FPS_HUD_CASE_ZERO_HP, test_zero_max_health_guard},
        {TEST_FPS_HUD_CASE_HIT_MARKER, test_hit_marker_and_damage_feed},
        {TEST_FPS_HUD_CASE_INVALID, test_hud_model_invalid_args}
    };
    TestSuiteDesc suite = {TEST_FPS_HUD_MODEL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
