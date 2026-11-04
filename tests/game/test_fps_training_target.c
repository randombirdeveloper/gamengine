#include "game/test_fps_training_target.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_combat.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_hud_model.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_interaction_state.h"
#include "game/fps_monster_defs.h"
#include "game/fps_render_settings.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_training_target.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_training_target_defs.h"

static void test_training_target_lifecycle(TestCaseContext *ctx)
{
    FpsMonster monster = {0};
    Vec3 pos = vec3_create(TEST_FPS_TARGET_SPAWN_X, TEST_FPS_TARGET_SPAWN_Y, TEST_FPS_TARGET_SPAWN_Z);
    TEST_CHECK_OK(ctx, fps_training_target_init(&monster, pos, TEST_FPS_TARGET_CUSTOM_HP));
    TEST_CHECK_U32_EQ(ctx, monster.role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_U32_EQ(ctx, monster.max_health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);
    TEST_CHECK_U32_EQ(ctx, monster.persistent_id, FPS_U32_ZERO);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.attack_duration > FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.hit_duration > FPS_F32_ZERO);

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_TARGET_DAMAGE, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP - TEST_FPS_TARGET_DAMAGE);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_OK(ctx, fps_training_target_step(&monster, TEST_FPS_TARGET_DELTA_TIME));
    TEST_CHECK_U32_EQ(ctx, monster.anim_ctrl.anim_state, FPS_MONSTER_ANIM_STATE_HIT);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.anim_time > FPS_F32_ZERO);
    TEST_CHECK_OK(ctx, fps_training_target_step(&monster, monster.anim_ctrl.hit_duration));
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_TARGET_LETHAL_DAMAGE, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, FPS_U32_ZERO);
    TEST_CHECK_TRUE(ctx, !monster.is_active);

    uint32_t generation = monster.generation;
    monster.persistent_id = TEST_FPS_TARGET_PERSISTENT_ID;
    TEST_CHECK_OK(ctx, fps_training_target_reset(&monster));
    TEST_CHECK_TRUE(ctx, monster.generation != generation);
    TEST_CHECK_U32_EQ(ctx, monster.anim_ctrl.anim_state, FPS_MONSTER_ANIM_STATE_IDLE);
    TEST_CHECK_FALSE(ctx, monster.anim_ctrl.death_registered);
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);
    TEST_CHECK_U32_EQ(ctx, monster.persistent_id, TEST_FPS_TARGET_PERSISTENT_ID);
}

static void test_training_target_scene_spawn_is_atomic(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        game->hospital.rooms[room].monster_spawn_count = FPS_U32_ZERO;
    }
    FpsHospitalPropInstance *instance = &game->hospital.prop_instances[FPS_U32_ZERO];
    *instance = (FpsHospitalPropInstance){0};
    instance->persistent_id = TEST_FPS_TARGET_PERSISTENT_ID;
    instance->role_id = FPS_INTERACTABLE_ROLE_TRAINING_TARGET;
    instance->position = vec3_create(TEST_FPS_TARGET_SPAWN_X, TEST_FPS_TARGET_SPAWN_Y, TEST_FPS_TARGET_SPAWN_Z);
    game->hospital.prop_instance_count = FPS_U32_ONE;
    game->hospital.training_target_health = TEST_FPS_TARGET_CUSTOM_HP;
    uint32_t prior_generation = game->next_monster_generation;

    TEST_CHECK_OK(ctx, fps_game_spawn_monsters(game));
    TEST_CHECK_U32_EQ(ctx, game->monster_count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].persistent_id, TEST_FPS_TARGET_PERSISTENT_ID);
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ZERO].generation != prior_generation);

    instance->is_despawned = true;
    TEST_CHECK_OK(ctx, fps_game_spawn_monsters(game));
    TEST_CHECK_U32_EQ(ctx, game->monster_count, FPS_U32_ZERO);

    instance->is_despawned = false;
    game->hospital.rooms[FPS_U32_ONE].monster_spawn_count = FPS_MONSTER_MAX_COUNT;
    game->monster_count = TEST_FPS_TARGET_SENTINEL_COUNT;
    game->next_monster_generation = TEST_FPS_TARGET_SENTINEL_GENERATION;
    TEST_CHECK_RESULT(ctx, fps_game_spawn_monsters(game), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_U32_EQ(ctx, game->monster_count, TEST_FPS_TARGET_SENTINEL_COUNT);
    TEST_CHECK_U32_EQ(ctx, game->next_monster_generation, TEST_FPS_TARGET_SENTINEL_GENERATION);
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].persistent_id, TEST_FPS_TARGET_PERSISTENT_ID);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_training_kill_does_not_affect_victory(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    Vec3 mission_pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_TARGET_SPAWN_Z);
    Vec3 target_pos = vec3_create(TEST_FPS_TARGET_SPAWN_X, FPS_F32_ZERO, TEST_FPS_TARGET_SPAWN_Z);

    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, mission_pos, FPS_F32_ZERO));
    game->monsters[FPS_U32_ZERO].health = TEST_FPS_TARGET_LOW_HP;
    game->monsters[FPS_U32_ZERO].max_health = TEST_FPS_TARGET_LOW_HP;

    TEST_CHECK_OK(ctx, fps_training_target_init(&game->monsters[FPS_U32_ONE], target_pos, TEST_FPS_TARGET_CUSTOM_HP));
    game->monster_count = FPS_U32_TWO;

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&game->monsters[FPS_U32_ONE], TEST_FPS_TARGET_OVERKILL, &audio));
    TEST_CHECK_TRUE(ctx, !game->monsters[FPS_U32_ONE].is_active);

    FpsGameInput input = {0};
    input.switch_slot = game->weapons.active_slot;
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].anim_ctrl.anim_time > FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, !game->is_victory);
    TEST_CHECK_U32_EQ(ctx, game->kill_count, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_training_target_reset(&game->monsters[FPS_U32_ONE]));
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].is_active);

    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&game->monsters[FPS_U32_ZERO], TEST_FPS_TARGET_OVERKILL, &audio));
    TEST_CHECK_TRUE(ctx, !game->monsters[FPS_U32_ZERO].is_active);

    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_TRUE(ctx, game->is_victory);
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].is_active);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_training_target_invalid_args(TestCaseContext *ctx)
{
    FpsMonster monster = {0};
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_RESULT(ctx, fps_training_target_init(NULL, pos, TEST_FPS_TARGET_CUSTOM_HP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_init(&monster, pos, FPS_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_step(NULL, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_step(&monster, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));
    TEST_CHECK_RESULT(ctx, fps_training_target_reset(&monster), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_training_target_weapons_damage_and_reset(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        game->hospital.rooms[room].monster_spawn_count = FPS_U32_ZERO;
    }
    FpsHospitalPropInstance *instance = &game->hospital.prop_instances[FPS_U32_ZERO];
    *instance = (FpsHospitalPropInstance){0};
    instance->persistent_id = TEST_FPS_TARGET_PERSISTENT_ID;
    instance->role_id = FPS_INTERACTABLE_ROLE_TRAINING_TARGET;
    instance->position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_TARGET_INTERACT_Z);
    instance->scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    instance->dimensions = vec3_create(FPS_INTERACT_TARGET_HALF_W * FPS_F32_TWO, FPS_INTERACT_TARGET_HEIGHT, FPS_INTERACT_TARGET_HALF_W * FPS_F32_TWO);
    instance->generation = FPS_U32_ONE;
    game->hospital.prop_instance_count = FPS_U32_ONE;
    game->hospital.training_target_health = TEST_FPS_TARGET_OVERKILL;
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_TARGET_PLAYER_Z);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    TEST_CHECK_OK(ctx, fps_game_spawn_monsters(game));
    TEST_CHECK_U32_EQ(ctx, game->monster_count, FPS_U32_ONE);

    FpsMonster *target = &game->monsters[FPS_U32_ZERO];
    TEST_CHECK_U32_EQ(ctx, target->role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, target->health, TEST_FPS_TARGET_OVERKILL);
    TEST_CHECK_U32_EQ(ctx, target->persistent_id, TEST_FPS_TARGET_PERSISTENT_ID);

    static const struct { uint32_t weapon; uint64_t shot; uint32_t dmg; } k_wpns[] = {
        {FPS_WEAPON_AK47, TEST_FPS_TARGET_SHOT_AK47, TEST_FPS_TARGET_DMG_AK47},
        {FPS_WEAPON_P90, TEST_FPS_TARGET_SHOT_P90, TEST_FPS_TARGET_DMG_P90},
        {FPS_WEAPON_GLOCK, TEST_FPS_TARGET_SHOT_GLOCK, TEST_FPS_TARGET_DMG_GLOCK},
        {FPS_WEAPON_SHOTGUN, TEST_FPS_TARGET_SHOT_SHOTGUN, TEST_FPS_TARGET_DMG_SHOTGUN},
        {FPS_WEAPON_KNIFE, TEST_FPS_TARGET_ATTACK_KNIFE, TEST_FPS_TARGET_DMG_KNIFE}
    };
    uint32_t exp_hp = TEST_FPS_TARGET_OVERKILL;
    for (size_t i = SIZE_ZERO; i < sizeof(k_wpns) / sizeof(k_wpns[INDEX_FIRST]); i += SIZE_ONE) {
        FpsDamageRequest req = {
            .monster_index = FPS_U32_ZERO, .target_generation = target->generation,
            .session_generation = game->session_generation, .source_id = k_wpns[i].shot,
            .weapon = k_wpns[i].weapon, .damage = k_wpns[i].dmg,
            .hit_position = target->position, .hit_normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE)
        };
        TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &req, NULL));
        exp_hp -= k_wpns[i].dmg;
        TEST_CHECK_U32_EQ(ctx, target->health, exp_hp);
    }

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(ctx, fps_render_snapshot_capture(game, &snapshot));
    TEST_CHECK_U32_EQ(ctx, snapshot.monsters[FPS_U32_ZERO].health, exp_hp);
    TEST_CHECK_U32_EQ(ctx, snapshot.monsters[FPS_U32_ZERO].role, FPS_MONSTER_ROLE_TRAINING);

    FpsRenderSettings settings = {
        .fov_degrees = TEST_FPS_TARGET_FOV_DEG,
        .near_plane = TEST_FPS_TARGET_NEAR_P,
        .far_plane = TEST_FPS_TARGET_FAR_P
    };
    float aspect = (float)TEST_FPS_TARGET_SCREEN_W / (float)TEST_FPS_TARGET_SCREEN_H;
    Mat4 vp = fps_gpu_camera_matrix(&snapshot.player, aspect, &settings);
    FpsHudModel hud = {0};
    FpsHudModelRequest hud_req = {
        .snapshot = &snapshot, .view_projection = vp,
        .screen_width = TEST_FPS_TARGET_SCREEN_W, .screen_height = TEST_FPS_TARGET_SCREEN_H,
        .delta_time = FPS_F32_ZERO
    };
    TEST_CHECK_OK(ctx, fps_hud_model_build(&hud_req, &hud));
    TEST_CHECK_U32_EQ(ctx, hud.enemy_bar_count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, hud.enemy_bars[FPS_U32_ZERO].role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, hud.enemy_bars[FPS_U32_ZERO].health, exp_hp);
    TEST_CHECK_TRUE(ctx, hud.enemy_bars[FPS_U32_ZERO].fill_width < hud.enemy_bars[FPS_U32_ZERO].bar_width);
    TEST_CHECK_TRUE(ctx, hud.enemy_bars[FPS_U32_ZERO].fill_width > FPS_F32_ZERO);

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    game->hospital.doors[FPS_U32_ZERO].is_locked = true;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(target, TEST_FPS_TARGET_OVERKILL, &audio));
    TEST_CHECK_FALSE(ctx, target->is_active);
    TEST_CHECK_U32_EQ(ctx, target->health, FPS_U32_ZERO);

    FpsGameInput input = {0};
    input.switch_slot = game->weapons.active_slot;
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_U32_EQ(ctx, game->kill_count, FPS_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, game->score, FPS_U32_ZERO);
    TEST_CHECK_FALSE(ctx, game->is_victory);
    TEST_CHECK_TRUE(ctx, game->hospital.doors[FPS_U32_ZERO].is_locked);

    uint32_t prior_gen = target->generation;
    FpsInteractionFocus bad_pid_focus = {
        .has_focus = true, .is_available = true,
        .target_kind = FPS_FOCUS_TARGET_TRAINING_TARGET, .action_kind = FPS_INTERACT_ACTION_TARGET_RESET,
        .target_index = FPS_U32_ZERO, .target_generation = prior_gen,
        .persistent_id = TEST_FPS_TARGET_WRONG_PID
    };
    bool valid = true;
    TEST_CHECK_OK(ctx, fps_interaction_focus_revalidate(&game->interaction.config, &game->player, &game->hospital,
        game->monsters, game->monster_count, false, FPS_U32_ZERO, &bad_pid_focus, &valid));
    TEST_CHECK_FALSE(ctx, valid);

    FpsInteractionFocus bad_gen_focus = bad_pid_focus;
    bad_gen_focus.persistent_id = TEST_FPS_TARGET_PERSISTENT_ID;
    bad_gen_focus.target_generation = prior_gen + TEST_FPS_TARGET_CUSTOM_HP;
    valid = true;
    TEST_CHECK_OK(ctx, fps_interaction_focus_revalidate(&game->interaction.config, &game->player, &game->hospital,
        game->monsters, game->monster_count, false, FPS_U32_ZERO, &bad_gen_focus, &valid));
    TEST_CHECK_FALSE(ctx, valid);

    game->interaction.current_focus = (FpsInteractionFocus){
        .has_focus = true, .is_available = true,
        .target_kind = FPS_FOCUS_TARGET_TRAINING_TARGET, .action_kind = FPS_INTERACT_ACTION_TARGET_RESET,
        .target_index = FPS_U32_ZERO, .target_generation = prior_gen,
        .persistent_id = TEST_FPS_TARGET_PERSISTENT_ID
    };
    TEST_CHECK_OK(ctx, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_TRUE(ctx, target->is_active);
    TEST_CHECK_U32_EQ(ctx, target->health, TEST_FPS_TARGET_OVERKILL);
    TEST_CHECK_TRUE(ctx, target->generation != prior_gen);

    game->interaction.interact_key_held = false;
    game->interaction.current_focus.target_generation = prior_gen;
    uint32_t gen_after_reset = target->generation;
    TEST_CHECK_OK(ctx, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_U32_EQ(ctx, target->generation, gen_after_reset);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

void test_fps_training_target_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_TARGET_CASE_LIFECYCLE, test_training_target_lifecycle},
        {TEST_FPS_TARGET_CASE_VICTORY, test_training_kill_does_not_affect_victory},
        {TEST_FPS_TARGET_CASE_SCENE_SPAWN, test_training_target_scene_spawn_is_atomic},
        {TEST_FPS_TARGET_CASE_WEAPONS, test_training_target_weapons_damage_and_reset},
        {TEST_FPS_TARGET_CASE_INVALID, test_training_target_invalid_args}
    };
    TestSuiteDesc suite = {TEST_FPS_TRAINING_TARGET_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
