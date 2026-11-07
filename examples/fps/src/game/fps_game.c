#include "game/fps_game.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_aim.h"
#include "game/fps_aim_rules.h"
#include "game/fps_combat.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_game_items.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_hospital_props.h"
#include "game/fps_magazine_props_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_monster_simulation.h"
#include "game/fps_monster_world.h"
#include "game/fps_scope_sway.h"
#include "game/fps_shot.h"
#include "game/fps_weapon_pose.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "memory/memory_defs.h"

static Quat game_camera_orientation(const FpsGame *game)
{
    if (game->interaction.gurney.phase != FPS_GURNEY_PHASE_STANDING) {
        return game->interaction.gurney.camera_orientation;
    }
    float pitch = game->player.pitch_degrees + game->weapons.sway.last_sway_degrees.y;
    float yaw = game->player.yaw_degrees + game->weapons.sway.last_sway_degrees.x;
    return quat_from_euler(math_deg_to_rad_f32(pitch), math_deg_to_rad_f32(yaw), FPS_F32_ZERO);
}

static EngineResult step_fire(FpsGame *game, FpsFeedbackWriter *feedback)
{
    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.room_lights = &game->room_lights;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;
    request.camera_orientation = game_camera_orientation(game);

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    EngineResult status = fps_shot_execute(&request, &result);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (result.accepted) {
        game->next_shot_id += U64_ONE;
        status = fps_shot_apply_to_game(game, &result, feedback);
    }
    return status;
}

static EngineResult step_player(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (fps_gurney_interaction_is_active(&game->interaction.gurney)) {
        return fps_gurney_interaction_apply_look(&game->interaction.gurney, &game->player,
            input->look_yaw_degrees, input->look_pitch_degrees);
    }
    EngineResult status = fps_player_update_look(&game->player, input->look_yaw_degrees, input->look_pitch_degrees);
    if (game->interaction.is_lying_on_gurney) { return status; }
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    Vec3 previous = game->player.position;
    bool can_sprint = input->sprint && (game->weapons.aim.blend < FPS_AIM_AIMED_THRESHOLD);
    if (status == ENGINE_RESULT_OK) {
        status = fps_player_update_movement(&game->player, input->move_forward, input->move_strafe,
            can_sprint, input->jump, delta_time, &event);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    status = fps_hospital_resolve_movement(&game->hospital, previous, game->player.position, FPS_F32_HALF, &game->player.position);
    if (status == ENGINE_RESULT_OK) { status = fps_build_wall_resolve_collision(&game->build_walls, game->player.position, FPS_F32_HALF, &game->player.position); }
    if (status == ENGINE_RESULT_OK && game->player.is_sprinting && event == FPS_AUDIO_EVENT_STEP_WALK) {
        engine_result_ignore(fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_KNIFE, game->player.position, NULL));
    }
    if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    return status;
}

static EngineResult step_melee(FpsGame *game, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game->weapons.active_slot != FPS_WEAPON_KNIFE || game->weapons.melee.phase == FPS_MELEE_PHASE_IDLE) {
        return ENGINE_RESULT_OK;
    }
    FpsWeaponPoseRequest pose_req = {&game->player, &game->weapons, game->elapsed_seconds, game->interaction.hand.weapon_lower_weight, game_camera_orientation(game)};
    FpsWeaponPose pose = {0};
    EngineResult status = fps_weapon_pose_resolve(&pose_req, &pose);
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t melee_audio = FPS_AUDIO_EVENT_NONE;
    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;
    const FpsWeaponProfile *kprof = &game->weapons.settings.weapons[FPS_WEAPON_KNIFE];
    status = fps_melee_step(&game->weapons.melee, delta_time, &game->hospital,
        pose.grip, pose.muzzle, &game->player, game->monsters, game->monster_count,
        kprof->backstab_damage, kprof->damage, &melee_audio, hits, &hit_count);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (game->weapons.melee.phase == FPS_MELEE_PHASE_ACTIVE &&
        game->last_applied_attack_id != game->weapons.melee.attack_id) {
        game->last_applied_attack_id = game->weapons.melee.attack_id;
        engine_result_ignore(fps_hospital_damage_props_in_radius(
            &game->hospital, pose.muzzle, FPS_MELEE_REACH_RADIUS, kprof->damage, NULL));
    }
    if (melee_audio != FPS_AUDIO_EVENT_NONE && feedback != NULL) {
        status = fps_feedback_emit_audio(feedback, melee_audio, pose.muzzle);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (size_t h = SIZE_ZERO; h < hit_count; h += SIZE_ONE) {
        uint32_t t_idx = hits[h].monster_index;
        if (t_idx >= game->monster_count) { continue; }
        const FpsMonster *t_m = &game->monsters[t_idx];
        FpsDamageRequest dmg_req = {
            .source_id = (uint64_t)game->weapons.melee.attack_id,
            .weapon = FPS_WEAPON_KNIFE,
            .monster_index = t_idx,
            .target_generation = t_m->generation,
            .session_generation = game->session_generation,
            .damage = hits[h].damage,
            .is_backstab = hits[h].is_backstab,
            .hit_position = hits[h].hit_position,
            .hit_normal = hits[h].hit_normal
        };
        status = fps_combat_apply_damage(game, &dmg_req, feedback);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}

static void step_aim_and_sway(FpsGame *game, const FpsGameInput *input, float delta_time, bool hand_busy, FpsFeedbackWriter *feedback)
{
    FpsAimWeaponScope scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
    engine_result_ignore(fps_aim_get_default_weapon_scope(game->weapons.active_slot, &scope));
    bool trick_playing = (game->weapons.vm_anim.is_playing && game->weapons.vm_anim.state == FPS_VM_ANIM_STATE_TRICK);
    FpsAimRuleContext actx = {
        .is_dead = (game->player.health == U32_ZERO),
        .is_paused = game->is_paused,
        .is_game_over = game->is_game_over,
        .is_victory = game->is_victory,
        .gurney_phase = game->interaction.gurney.phase,
        .hand_interaction_phase = game->interaction.active_hand_action,
        .weapon_trick_active = trick_playing,
        .reload_active = game->weapons.slots[game->weapons.active_slot].is_reloading,
        .slot_switch_active = false,
        .melee_active = (game->weapons.melee.phase != FPS_MELEE_PHASE_IDLE),
        .is_airborne = !game->player.is_grounded
    };
    FpsAimRuleAction rule_act = fps_aim_rules_evaluate(&actx, &scope);
    bool force_exit = (rule_act == FPS_AIM_RULE_FORCE_EXIT) || hand_busy;
    bool deny_enter = (rule_act != FPS_AIM_RULE_ALLOW) || hand_busy;
    FpsAimInput aim_in = {
        .aim_held = input->aim_held,
        .aim_pressed = input->aim_pressed_edge,
        .zoom_step = input->zoom_step,
        .zoom_cycle = input->zoom_cycle_edge,
        .hold_breath = input->hold_breath
    };
    FpsAimPhase prev_phase = game->weapons.aim.phase;
    engine_result_ignore(fps_aim_update(&game->weapons.aim, &aim_in, &scope, &game->aim_settings, game->weapons.active_slot, force_exit, deny_enter, delta_time));
    if (prev_phase != game->weapons.aim.phase) {
        if (game->weapons.aim.phase == FPS_AIM_PHASE_ENTERING && scope.overlay) {
            engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_SCOPE_IN, game->player.position));
        } else if (game->weapons.aim.phase == FPS_AIM_PHASE_EXITING && scope.overlay) {
            engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_SCOPE_OUT, game->player.position));
        }
    }
    FpsScopeSwayInput sway_in = {
        .aim_active = (game->weapons.aim.blend > FLOAT_ZERO),
        .breath_enabled = (game->weapons.active_slot == FPS_WEAPON_SNIPER),
        .hold_breath_down = input->hold_breath,
        .stance = game->player.stance,
        .is_moving = game->player.is_moving,
        .blend = game->weapons.aim.blend,
        .base_sway_degrees = (game->weapons.active_slot == FPS_WEAPON_SNIPER) ? FPS_SWAY_SNIPER_BASE_DEG : FLOAT_ZERO,
        .elapsed_seconds = game->elapsed_seconds,
        .delta_time = delta_time
    };
    FpsScopeSwayOutput sway_out = (FpsScopeSwayOutput)CORE_ZERO_INIT;
    engine_result_ignore(fps_scope_sway_update(&game->weapons.sway, &sway_in, &sway_out));
    if (sway_out.event_breath_in) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_BREATH_IN, game->player.position));
    }
    if (sway_out.event_breath_out) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_BREATH_OUT, game->player.position));
    }
}

static EngineResult step_weapons(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    EngineResult status = ENGINE_RESULT_OK;
    bool trick_playing = (game->weapons.vm_anim.is_playing && game->weapons.vm_anim.state == FPS_VM_ANIM_STATE_TRICK);
    bool hand_busy = (game->interaction.active_hand_action == FPS_HAND_ACTION_INTERACT ||
        game->interaction.is_lying_on_gurney || input->throw_grenade || input->throw_flash || input->throw_smoke || input->weapon_trick || trick_playing);
    step_aim_and_sway(game, input, delta_time, hand_busy, feedback);
    if (!hand_busy && input->switch_slot < FPS_WEAPON_COUNT &&
        input->switch_slot != game->weapons.active_slot &&
        game->weapons.slots[input->switch_slot].is_unlocked) {
        EngineResult sw_status = fps_weapon_switch_slot(&game->weapons, input->switch_slot, &event);
        if (sw_status == ENGINE_RESULT_OK) {
            status = fps_feedback_emit_audio(feedback, event, game->player.position);
        }
    }
    if (status == ENGINE_RESULT_OK && !hand_busy && input->reload &&
        fps_action_arbiter_can_start(&game->interaction, &game->weapons, FPS_HAND_ACTION_RELOAD)) {
        status = fps_weapon_reload(&game->weapons, &event);
        if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    }
    if (status == ENGINE_RESULT_OK && !hand_busy && input->fire) { status = step_fire(game, feedback); }
    FpsReloadEventBatch reload_events = {0};
    if (status == ENGINE_RESULT_OK) {
        status = fps_weapon_update_events(&game->weapons, delta_time, &reload_events);
    }
    if (status == ENGINE_RESULT_OK) {
        for (uint32_t e = U32_ZERO; status == ENGINE_RESULT_OK && e < reload_events.count; e += U32_ONE) {
            const FpsReloadEvent *ev = &reload_events.events[e];
            if (ev->audio_event != FPS_AUDIO_EVENT_NONE) {
                status = fps_feedback_emit_audio(feedback, ev->audio_event, game->player.position);
            }
            if (status == ENGINE_RESULT_OK && ev->spawn_dropped_mag) {
                FpsWeaponPoseRequest pose_req = {&game->player, &game->weapons, game->elapsed_seconds, game->interaction.hand.weapon_lower_weight, game_camera_orientation(game)};
                FpsWeaponPose pose = {0};
                EngineResult pose_status = fps_weapon_pose_resolve(&pose_req, &pose);
                if (pose_status == ENGINE_RESULT_OK) {
                    Vec3 eject_dir = vec3_create(FPS_F32_ZERO, -FPS_MAGAZINE_EJECT_SPEED, FPS_F32_ZERO);
                    if (game->player.velocity_y < FPS_F32_ZERO) { eject_dir.y += game->player.velocity_y; }
                    status = fps_feedback_emit_mag_drop(feedback, game->weapons.active_slot, pose.magwell, eject_dir);
                }
            }
        }
    }
    if (status == ENGINE_RESULT_OK && !hand_busy) { status = step_melee(game, delta_time, feedback); }
    return status;
}

EngineResult fps_game_update(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO ||
        !isfinite(input->move_forward) || !isfinite(input->move_strafe) || !isfinite(input->look_yaw_degrees) ||
        !isfinite(input->look_pitch_degrees) || game->monster_count > FPS_MONSTER_MAX_COUNT || game->weapons.active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->is_game_over || game->is_victory || game->is_paused) {
        fps_action_arbiter_cancel_all(&game->interaction, &game->weapons, game->is_game_over);
        return game->is_paused ? ENGINE_RESULT_OK : fps_monster_simulation_finish_deaths(game, delta_time);
    }
    if (game->tick == UINT64_MAX) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    EngineResult validation = fps_feedback_writer_validate(feedback, game->session_generation, game->tick + U64_ONE, FPS_FEEDBACK_MIN_TICK_EVENTS);
    if (validation != ENGINE_RESULT_OK) { return validation; }
    game->tick += U64_ONE;
    game->elapsed_seconds += delta_time;
    if (input->flashlight_toggle) {
        game->flashlight_enabled = !game->flashlight_enabled;
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_EQUIP, game->player.position));
    }
    FpsGameInput effective_input = *input;
    bool blocked = game->interaction.active_hand_action != FPS_HAND_ACTION_NONE ||
        game->interaction.gurney.phase != FPS_GURNEY_PHASE_STANDING ||
        game->weapons.slots[game->weapons.active_slot].is_reloading;
    EngineResult status = fps_binoculars_step(&game->binoculars, &effective_input, blocked, delta_time);
    input = &effective_input;
    uint32_t prev_room = game->hospital.active_room_index;
    if (status == ENGINE_RESULT_OK) { status = step_player(game, input, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK) { status = fps_game_items_step_actions(game, input, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK) { status = step_weapons(game, input, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK) { status = fps_monster_simulation_step(game, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK && game->hospital.active_room_index != prev_room && game->hospital.active_room_index < FPS_HOSPITAL_ROOM_COUNT) {
        uint32_t room = game->hospital.active_room_index;
        engine_result_ignore(fps_progression_advance_section(&game->progression, room));
        engine_result_ignore(fps_progression_register_checkpoint(&game->progression, room));
        engine_result_ignore(fps_objective_manager_notify_event(&game->progression.objectives, FPS_OBJECTIVE_TYPE_REACH_VOLUME, (uint64_t)room, FPS_U32_ONE));
        engine_result_ignore(fps_encounter_trigger(&game->encounters[room], &game->encounter_descs[room]));
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_interaction_state_step(&game->interaction, game, input->interact || (game->interaction.gurney.phase == FPS_GURNEY_PHASE_LYING && input->jump), delta_time, feedback);
    }
    if (status == ENGINE_RESULT_OK) { status = fps_room_light_update(&game->room_lights, delta_time); }
    if (game->is_victory || game->is_game_over) {
        engine_result_ignore(fps_progression_complete_mission(&game->progression, game->elapsed_seconds, game->is_victory));
    }
    return status;
}
