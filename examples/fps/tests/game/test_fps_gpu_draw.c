#include "game/test_fps_gpu_draw.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_monster_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"

static void test_commands(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fps_gpu_assets_resize(view, TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION));
    RhiRenderPassDesc desc = {0};
    desc.color_attachment_count = U32_ONE;
    desc.color_attachments[INDEX_FIRST].texture = fixture.backend.swapchain_texture;
    TEST_CHECK_OK(context, rhi_cmd_begin_render_pass(&view->commands, &desc));
    TEST_CHECK_OK(context, fps_gpu_draw_world(view, game));
    Vec3 below_eye = game->player.position;
    below_eye.x += FPS_F32_HALF;
    below_eye.y += game->player.current_eye_height - FPS_F32_HALF;
    below_eye.z += FPS_F32_ONE;
    Vec3 projected = mat4_transform_vec3(view->view_projection, below_eye);
    TEST_CHECK_TRUE(context, projected.x > FPS_F32_ZERO);
    TEST_CHECK_TRUE(context, projected.y < FPS_F32_ZERO);
    uint32_t previous_count = view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_weapon(view, game));
    uint32_t with_mag_commands = view->commands.command_count - previous_count;
    TEST_CHECK_TRUE(context, with_mag_commands > U32_ZERO);
    snapshot.weapons.slots[snapshot.weapons.active_slot].reload.has_magazine = false;
    uint32_t before_no_mag = view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_weapon(view, game));
    uint32_t no_mag_commands = view->commands.command_count - before_no_mag;
    TEST_CHECK_TRUE(context, with_mag_commands > no_mag_commands);
    snapshot.weapons.slots[snapshot.weapons.active_slot].reload.mag_in_hand = true;
    uint32_t before_hand_mag = view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_weapon(view, game));
    uint32_t hand_mag_commands = view->commands.command_count - before_hand_mag;
    TEST_CHECK_TRUE(context, hand_mag_commands > no_mag_commands);
    snapshot.weapons.slots[snapshot.weapons.active_slot].reload.has_magazine = true;
    snapshot.weapons.slots[snapshot.weapons.active_slot].reload.mag_in_hand = false;
    snapshot.binoculars.state = FPS_BINOCULARS_STATE_ACTIVE;
    snapshot.binoculars.raise_blend = FPS_F32_ONE;
    uint32_t before_binoculars = view->commands.command_count;
    TEST_CHECK_OK(context, fps_gpu_draw_weapon(view, game));
    TEST_CHECK_U32_EQ(context, view->commands.command_count, before_binoculars);
    TEST_CHECK_OK(context, fps_gpu_draw_hud(view, game));
    snapshot.monster_count = U32_ONE;
    snapshot.player.position = vec3_zero();
    snapshot.player.yaw_degrees = FPS_F32_ZERO;
    snapshot.player.pitch_degrees = FPS_F32_ZERO;
    view->settings.fov_degrees = TEST_GPU_HIGH_FOV_DEG;
    FpsRenderMonster *corpse = &snapshot.monsters[INDEX_FIRST];
    *corpse = (FpsRenderMonster){0};
    corpse->monster_kind = FPS_MONSTER_TANK;
    corpse->role = FPS_MONSTER_ROLE_MISSION;
    corpse->position = vec3_create(TEST_GPU_EDGE_CORPSE_X, FPS_F32_ZERO, TEST_GPU_EDGE_CORPSE_Z);
    corpse->yaw_degrees = TEST_GPU_EDGE_CORPSE_YAW;
    corpse->is_active = false;
    corpse->animation.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
    corpse->animation.death_duration = FPS_F32_ONE;
    corpse->animation.anim_time = FPS_F32_ONE;
    view->commands.command_count = U32_ZERO;
    TEST_CHECK_OK(context, fps_gpu_draw_world(view, game));
    uint32_t finished_corpse_cmds = view->commands.command_count;
    corpse->animation.anim_time = FPS_F32_HALF;
    view->commands.command_count = U32_ZERO;
    TEST_CHECK_OK(context, fps_gpu_draw_world(view, game));
    uint32_t drawn_corpse_cmds = view->commands.command_count;
    TEST_CHECK_TRUE(context, drawn_corpse_cmds > finished_corpse_cmds);
    TEST_CHECK_OK(context, rhi_cmd_end_render_pass(&view->commands));
    TEST_CHECK_RESULT(context, fps_gpu_draw_world(NULL, game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_draw_weapon(view, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_draw_hud(NULL, game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_draw_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_DRAW_CASE, test_commands}};
    TestSuiteDesc suite = {TEST_GPU_DRAW_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
