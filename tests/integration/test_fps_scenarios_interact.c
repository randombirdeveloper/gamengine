#include "integration/test_fps_scenarios_interact.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_gurney_interaction.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_surface_query.h"
#include "game/fps_viewmodel_anim.h"
#include "game/fps_weapon_defs.h"
#include "integration/test_fps_scenarios_interact_defs.h"

static void test_knife_cancel_no_ghost(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_KNIFE, &audio));
    Vec3 m_pos = game->player.position;
    m_pos.z += TEST_FPS_SCN_INTERACT_F32_ONE;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_INTERACT_U32_ZERO], FPS_MONSTER_ZOMBIE, m_pos, TEST_FPS_SCN_INTERACT_F32_ZERO));
    game->monsters[TEST_FPS_SCN_INTERACT_U32_ZERO].health = TEST_FPS_SCN_INTERACT_MONSTER_HP;
    game->monster_count = TEST_FPS_SCN_INTERACT_U32_ONE;
    FpsViewmodelAnimState *vm_anim = &game->weapons.vm_anim;
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(vm_anim, FPS_VM_ANIM_STATE_SWING, FPS_WEAPON_KNIFE, TEST_FPS_SCN_INTERACT_SWING_SEC));
    TEST_CHECK_TRUE(ctx, vm_anim->is_playing);
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_cancel(vm_anim));
    TEST_CHECK_FALSE(ctx, vm_anim->is_playing);
    for (uint32_t i = TEST_FPS_SCN_INTERACT_U32_ZERO; i < TEST_FPS_SCN_INTERACT_U32_FIVE; i += TEST_FPS_SCN_INTERACT_U32_ONE) {
        FpsGameInput input = {.switch_slot = FPS_WEAPON_KNIFE};
        TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_INTERACT_DT, NULL));
    }
    TEST_CHECK_U32_EQ(ctx, game->monsters[TEST_FPS_SCN_INTERACT_U32_ZERO].health, TEST_FPS_SCN_INTERACT_MONSTER_HP);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_door_leaf_surface_collision(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    FpsHospitalDoor *door = &hospital.doors[TEST_FPS_SCN_INTERACT_U32_ZERO];
    Ray3 ray = ray3_create(
        vec3_create(TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_EYE_Y, TEST_FPS_SCN_INTERACT_RAY_ORIGIN_Z),
        vec3_create(TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_F32_ONE));
    FpsSurfaceHit hit_closed = {0};
    TEST_CHECK_OK(ctx, fps_surface_query_ray(&hospital, ray, TEST_FPS_SCN_INTERACT_RAY_MAX, &hit_closed));
    TEST_CHECK_TRUE(ctx, hit_closed.hit);
    TEST_CHECK_U32_EQ(ctx, hit_closed.surface.kind, (uint32_t)FPS_SURFACE_DOOR);
    door->has_hinge_state = true;
    door->has_explicit_angle = true;
    door->current_angle_deg = TEST_FPS_SCN_INTERACT_HALF_DEG;
    door->target_angle_deg = TEST_FPS_SCN_INTERACT_HALF_DEG;
    Ray3 gap_ray = ray3_create(
        vec3_create(1.1f, TEST_FPS_SCN_INTERACT_EYE_Y, TEST_FPS_SCN_INTERACT_RAY_ORIGIN_Z),
        vec3_create(TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_F32_ONE));
    FpsSurfaceHit hit_open = {0};
    TEST_CHECK_OK(ctx, fps_surface_query_ray(&hospital, gap_ray, TEST_FPS_SCN_INTERACT_RAY_MAX, &hit_open));
    TEST_CHECK_TRUE(ctx, hit_open.distance > hit_closed.distance + TEST_FPS_SCN_INTERACT_F32_ONE);
}

static void test_door_closing_obstruction(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    FpsHospitalDoor *door = &hospital.doors[TEST_FPS_SCN_INTERACT_U32_ZERO];
    door->is_open = true;
    door->has_hinge_state = true;
    door->current_angle_deg = TEST_FPS_SCN_INTERACT_HALF_DEG;
    door->target_angle_deg = TEST_FPS_SCN_INTERACT_F32_ZERO;
    Vec3 actor_pos = vec3_create(TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_F32_ZERO, TEST_FPS_SCN_INTERACT_DOOR_Z);
    Vec3 resolved = {0};
    TEST_CHECK_OK(ctx, fps_hospital_resolve_movement(&hospital, actor_pos, actor_pos, 0.4f, &resolved));
    TEST_CHECK_FLOAT_NEAR(ctx, resolved.z, TEST_FPS_SCN_INTERACT_DOOR_Z, 0.05f);
}

static void test_adjacent_focus_disambig(TestCaseContext *ctx)
{
    FpsInteractionFocusConfig cfg = {0};
    TEST_CHECK_OK(ctx, fps_interaction_focus_default_config(&cfg));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    hospital.prop_instance_count = TEST_FPS_SCN_INTERACT_U32_ONE;
    hospital.prop_instances[INDEX_FIRST] = (FpsHospitalPropInstance){
        .room_index = 0, .model_kind = FPS_HOSPITAL_PROP_FRIDGE, .role_id = FPS_INTERACTABLE_ROLE_FRIDGE,
        .position = vec3_create(0.5f, 0.0f, -16.0f), .scale = vec3_create(1.0f, 1.0f, 1.0f),
        .dimensions = vec3_create(0.8f, 1.8f, 0.8f), .generation = 1U
    };
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_create(0.5f, 0.0f, -17.5f)));
    player.yaw_degrees = 0.0f;
    player.pitch_degrees = 0.0f;
    FpsInteractionFocus focus = {0};
    TEST_CHECK_OK(ctx, fps_interaction_focus_evaluate(&cfg, &player, &hospital, NULL, 0, false, UINT32_MAX, NULL, TEST_FPS_SCN_INTERACT_DT, &focus));
    TEST_CHECK_TRUE(ctx, focus.has_focus);
    TEST_CHECK_U32_EQ(ctx, focus.target_kind, (uint32_t)FPS_FOCUS_TARGET_FRIDGE);
}

static void test_gurney_single_exit_clear(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    hospital.prop_instance_count = 1U;
    hospital.prop_instances[INDEX_FIRST] = (FpsHospitalPropInstance){
        .room_index = 0, .model_kind = FPS_HOSPITAL_PROP_GURNEY, .role_id = FPS_INTERACTABLE_ROLE_GURNEY,
        .position = vec3_create(0.0f, 0.0f, -18.0f),
        .dimensions = vec3_create(1.0f, 0.8f, 2.0f), .scale = vec3_create(1.0f, 1.0f, 1.0f), .generation = 1U
    };
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_create(0.0f, 0.0f, -19.0f)));
    FpsGurneyInteraction gurney = {0};
    TEST_CHECK_OK(ctx, fps_gurney_interaction_init(&gurney));
    bool accepted = false;
    TEST_CHECK_OK(ctx, fps_gurney_interaction_start_lie(&gurney, &player, &hospital, 0, 1U, &accepted));
    TEST_CHECK_TRUE(ctx, accepted);
    gurney.phase = FPS_GURNEY_PHASE_LYING;
    TEST_CHECK_OK(ctx, fps_gurney_interaction_request_stand(&gurney, &player, &hospital, NULL, 0, &accepted));
    TEST_CHECK_TRUE(ctx, accepted);
    TEST_CHECK_U32_EQ(ctx, gurney.phase, FPS_GURNEY_PHASE_RISING);
}

static void test_gurney_both_exits_blocked(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    hospital.prop_instance_count = 1U;
    hospital.prop_instances[INDEX_FIRST] = (FpsHospitalPropInstance){
        .room_index = 0, .model_kind = FPS_HOSPITAL_PROP_GURNEY, .role_id = FPS_INTERACTABLE_ROLE_GURNEY,
        .position = vec3_create(0.0f, 0.0f, -18.0f), .dimensions = vec3_create(1.0f, 0.8f, 2.0f),
        .scale = vec3_create(1.0f, 1.0f, 1.0f), .generation = 1U
    };
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_create(0.0f, 0.0f, -19.0f)));
    FpsGurneyInteraction gurney = {0};
    TEST_CHECK_OK(ctx, fps_gurney_interaction_init(&gurney));
    bool accepted = false;
    TEST_CHECK_OK(ctx, fps_gurney_interaction_start_lie(&gurney, &player, &hospital, 0, 1U, &accepted));
    TEST_CHECK_TRUE(ctx, accepted);
    gurney.phase = FPS_GURNEY_PHASE_LYING;
    FpsMonster blocking[TEST_FPS_SCN_INTERACT_BLOCKING_COUNT] = {0};
    Vec3 block0 = vec3_add(hospital.prop_instances[INDEX_FIRST].position, gurney.profile.exit_offsets[0]);
    Vec3 block1 = vec3_add(hospital.prop_instances[INDEX_FIRST].position, gurney.profile.exit_offsets[1]);
    TEST_CHECK_OK(ctx, fps_monster_init(&blocking[0], FPS_MONSTER_ZOMBIE, block0, TEST_FPS_SCN_INTERACT_F32_ZERO));
    TEST_CHECK_OK(ctx, fps_monster_init(&blocking[1], FPS_MONSTER_ZOMBIE, block1, TEST_FPS_SCN_INTERACT_F32_ZERO));
    TEST_CHECK_OK(ctx, fps_gurney_interaction_request_stand(&gurney, &player, &hospital, blocking, TEST_FPS_SCN_INTERACT_BLOCKING_COUNT, &accepted));
    TEST_CHECK_FALSE(ctx, accepted);
    TEST_CHECK_TRUE(ctx, gurney.exit_blocked);
    TEST_CHECK_U32_EQ(ctx, gurney.phase, FPS_GURNEY_PHASE_LYING);
}

static const TestCaseDesc CASES[] = {
    { TEST_FPS_SCN_INTERACT_CASE_KNIFE_CANCEL, test_knife_cancel_no_ghost },
    { TEST_FPS_SCN_INTERACT_CASE_DOOR_COLLISION, test_door_leaf_surface_collision },
    { TEST_FPS_SCN_INTERACT_CASE_DOOR_OBSTRUCT, test_door_closing_obstruction },
    { TEST_FPS_SCN_INTERACT_CASE_FOCUS_DISAMBIG, test_adjacent_focus_disambig },
    { TEST_FPS_SCN_INTERACT_CASE_GURNEY_SINGLE, test_gurney_single_exit_clear },
    { TEST_FPS_SCN_INTERACT_CASE_GURNEY_BLOCKED, test_gurney_both_exits_blocked }
};

void test_fps_scenarios_interact_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SCN_INTERACT_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
