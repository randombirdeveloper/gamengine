#include "game/test_fps_game_module_bootstrap.h"
#include "core/core_defs.h"
#include "core/engine_bootstrap.h"
#include "core/engine_app_defs.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_ui_renderer.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_bootstrap.h"
#include "game/test_fps_game_lifecycle_defs.h"
#include "game/fps_game_module_types.h"
#include "game/fps_animation_presentation.h"
#include "game/fps_monster_world.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_interaction_tuning_defs.h"

static void test_bootstrap(TestCaseContext *context)
{
    FpsGameModule *module = NULL;
    TEST_CHECK_RESULT(context, fps_game_module_bootstrap(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_create(context->allocator, NULL, NULL, &module));
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_RESULT(context, desc.vtable.init(module), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_TRUE(context, fps_game_module_get_game(module) == NULL);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(module));
    TEST_CHECK_RESULT(context, fps_game_module_set_weapon_settings(module, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
}

static void test_clip_timing(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGameModule *module = NULL;
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    module->vfs = &fixture.vfs;
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(module));
    FpsGame *game = module->game;
    TEST_CHECK_TRUE(context, game->has_animation_timing);
    TEST_CHECK_TRUE(context, game->has_interaction_tuning);
    TEST_CHECK_FLOAT_NEAR(context,
        game->interaction.hand.tuning.reach_seconds,
        TEST_FPS_TUNING_REACH, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context,
        game->interaction.gurney.profile.rising_duration,
        TEST_FPS_TUNING_RISE, TEST_FPS_TUNING_EPSILON);
    FpsAnimationPresentation *assets = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_create(context->allocator, &fixture.vfs, &assets));
    const AssetSkeletalClip *attack = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_clip(assets, FPS_CLIP_NPC_ATTACK, &attack));
    TEST_CHECK_FLOAT_NEAR(context, game->animation_timing.attack_marker, attack->markers[U32_ZERO].time_seconds, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->animation_timing.attack_duration, attack->duration_seconds, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_restart(game));
    FpsMonster *monster = &game->monsters[U32_ZERO];
    TEST_CHECK_FLOAT_NEAR(context, monster->anim_ctrl.attack_marker_time, game->animation_timing.attack_marker, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, monster->anim_ctrl.attack_duration, attack->duration_seconds, MATH_EPSILON_F32);
    uint32_t audio = U32_ZERO;
    uint32_t damage = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_apply_damage(monster, U32_ONE, &audio));
    TEST_CHECK_U32_EQ(context, monster->ai_state, FPS_AI_STATE_HURT);
    TEST_CHECK_U32_EQ(context, monster->anim_ctrl.anim_state, FPS_MONSTER_ANIM_STATE_HIT);
    TEST_CHECK_OK(context, fps_monster_step_world(monster, &game->hospital, &game->player,
        monster->anim_ctrl.hit_duration * FPS_F32_HALF, &audio, &damage));
    TEST_CHECK_U32_EQ(context, monster->ai_state, FPS_AI_STATE_HURT);
    TEST_CHECK_U32_EQ(context, damage, U32_ZERO);
    TEST_CHECK_OK(context, fps_monster_step_world(monster, &game->hospital, &game->player,
        monster->anim_ctrl.hit_duration, &audio, &damage));
    TEST_CHECK_TRUE(context, monster->ai_state != FPS_AI_STATE_HURT);
    TEST_CHECK_OK(context, fps_monster_apply_damage(monster, monster->health, &audio));
    game->is_victory = true;
    float death_time = monster->anim_ctrl.anim_time;
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_F32_HALF));
    TEST_CHECK_TRUE(context, monster->anim_ctrl.anim_time > death_time);
    death_time = monster->anim_ctrl.anim_time;
    game->is_paused = true;
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_F32_HALF));
    TEST_CHECK_FLOAT_NEAR(context, monster->anim_ctrl.anim_time, death_time, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_animation_presentation_destroy(assets));
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_landing_startup(TestCaseContext *context)
{
    EngineBootstrap bootstrap = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, engine_bootstrap_init(&bootstrap, context->allocator, false));
    TestFpsGpuFixture fixture = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    PlatformWindow window = CORE_ZERO_INIT;
    window.config.width = ENGINE_APP_DEFAULT_WINDOW_WIDTH;
    window.config.height = ENGINE_APP_DEFAULT_WINDOW_HEIGHT;
    window.config.focusable = true;
    window.render_device = &fixture.device;
    FpsGameModule *module = NULL;
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, &window, NULL, &module));
    module->vfs = &fixture.vfs;
    module->i18n = bootstrap.i18n;
    TEST_CHECK_OK(context, fps_game_module_bootstrap(module));
    TEST_CHECK_TRUE(context, module->game->is_paused);
    TEST_CHECK_U32_EQ(context, (uint32_t)module->gpu_view->ui_renderer->menu.active_screen, (uint32_t)FPS_MENU_SCREEN_LANDING);
    TEST_CHECK_TRUE(context, rhi_texture_handle_is_valid(module->gpu_view->ui_renderer->landing_bg_texture));
    for (uint32_t index = U32_ZERO; index < FPS_SHOP_ITEM_COUNT; index += U32_ONE) {
        TEST_CHECK_TRUE(context, rhi_texture_handle_is_valid(module->gpu_view->ui_renderer->shop_images[index]));
    }
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    test_fps_gpu_fixture_cleanup(&fixture);
    TEST_CHECK_OK(context, engine_bootstrap_cleanup(&bootstrap));
}

void test_fps_game_module_bootstrap_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_LANDING_STARTUP, test_landing_startup},{TEST_FPS_BOOTSTRAP_CASE, test_bootstrap}, {TEST_FPS_BOOTSTRAP_TIMING, test_clip_timing}};
    TestSuiteDesc suite = {TEST_FPS_BOOTSTRAP_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
