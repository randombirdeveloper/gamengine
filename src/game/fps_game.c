#include "game/fps_game.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_combat.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_monster_defs.h"
#include "game/fps_monster_world.h"
#include "game/fps_training_target.h"
#include "game/fps_shot.h"
#include "game/fps_weapon_pose.h"
#include "math/scalar_ops.h"
#include "memory/memory_defs.h"

static EngineResult step_fire(FpsGame *game, FpsFeedbackWriter *feedback)
{
    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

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
    if (status == ENGINE_RESULT_OK) {
        status = fps_player_update_movement(&game->player, input->move_forward, input->move_strafe,
            input->sprint, input->jump, delta_time, &event);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    status = fps_hospital_resolve_movement(&game->hospital, previous, game->player.position, FPS_F32_HALF, &game->player.position);
    if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    return status;
}

static EngineResult step_melee(FpsGame *game, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game->weapons.active_slot != FPS_WEAPON_KNIFE || game->weapons.melee.phase == FPS_MELEE_PHASE_IDLE) {
        return ENGINE_RESULT_OK;
    }
    FpsWeaponPoseRequest pose_req = {&game->player, &game->weapons, game->elapsed_seconds};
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

static EngineResult step_weapons(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    EngineResult status = ENGINE_RESULT_OK;
    bool hand_busy = (game->interaction.active_hand_action == FPS_HAND_ACTION_INTERACT || game->interaction.is_lying_on_gurney);
    if (!hand_busy && input->switch_slot < FPS_WEAPON_COUNT && input->switch_slot != game->weapons.active_slot) {
        status = fps_weapon_switch_slot(&game->weapons, input->switch_slot, &event);
        if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    }
    if (status == ENGINE_RESULT_OK && !hand_busy && input->reload &&
        fps_action_arbiter_can_start(&game->interaction, &game->weapons, FPS_HAND_ACTION_RELOAD)) {
        status = fps_weapon_reload(&game->weapons, &event);
        if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    }
    if (status == ENGINE_RESULT_OK && !hand_busy && input->fire) { status = step_fire(game, feedback); }
    if (status == ENGINE_RESULT_OK) { status = fps_weapon_update(&game->weapons, delta_time); }
    if (status == ENGINE_RESULT_OK && !hand_busy) { status = step_melee(game, delta_time, feedback); }
    return status;
}

typedef struct FpsMonsterStep {
    FpsGame *game;
    uint32_t defense;
    float delta_time;
    FpsFeedbackWriter *feedback;
} FpsMonsterStep;

static EngineResult step_monster(const FpsMonsterStep *step, FpsMonster *monster)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    FpsGame *game = step->game;
    FpsFeedbackWriter *feedback = step->feedback;
    EngineResult status = fps_monster_step_world(monster, &game->hospital, &game->player, step->delta_time, &event, &damage);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = fps_feedback_emit_audio(feedback, event, monster->position);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (damage > FPS_U32_ZERO) {
        uint32_t taken = FPS_U32_ZERO;
        status = fps_player_apply_damage(&game->player, damage, step->defense, &taken);
        if (game->player.health == FPS_U32_ZERO) {
            game->is_game_over = true;
            fps_gurney_interaction_release(&game->interaction.gurney, &game->player, &game->hospital, false);
            fps_action_arbiter_cancel_all(&game->interaction, &game->weapons, true);
        }
    }
    return status;
}

static EngineResult step_monsters(FpsGame *game, float delta_time, FpsFeedbackWriter *feedback)
{
    uint32_t defense = FPS_U32_ZERO;
    EngineResult status = fps_equipment_get_total_defense(&game->equipment, &defense);
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t active_count = FPS_U32_ZERO;
    uint32_t mission_monster_count = FPS_U32_ZERO;
    bool outer_cleared = true;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_ROOM_COUNT; index += FPS_U32_ONE) {
        game->hospital.rooms[index].is_cleared = true;
    }
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        if (monster->role == FPS_MONSTER_ROLE_TRAINING) {
            status = fps_training_target_step(monster, delta_time);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        mission_monster_count += FPS_U32_ONE;
        if (!monster->is_active) {
            bool unused_damage = false;
            bool unused_score = false;
            status = fps_monster_anim_update(&monster->anim_ctrl, FPS_AI_STATE_DEAD, delta_time, false, &unused_damage, &unused_score);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        active_count += FPS_U32_ONE;
        uint32_t room = FPS_U32_ZERO;
        status = fps_hospital_get_room_by_position(&game->hospital, monster->patrol_origin, &room);
        if (status != ENGINE_RESULT_OK) { return status; }
        game->hospital.rooms[room].is_cleared = false;
        if (room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_cleared = false; }
        FpsMonsterStep step = {game, defense, delta_time, feedback};
        status = step_monster(&step, monster);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (outer_cleared) { game->hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked = false; }
    status = fps_hospital_get_room_by_position(&game->hospital, game->player.position, &game->hospital.active_room_index);
    if (active_count == FPS_U32_ZERO && mission_monster_count > FPS_U32_ZERO) { game->is_victory = true; }
    return status;
}

EngineResult fps_game_update(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO ||
        !isfinite(input->move_forward) || !isfinite(input->move_strafe) || !isfinite(input->look_yaw_degrees) ||
        !isfinite(input->look_pitch_degrees) || game->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->is_game_over || game->is_victory || game->is_paused) {
        fps_action_arbiter_cancel_all(&game->interaction, &game->weapons, game->is_game_over);
        return ENGINE_RESULT_OK;
    }
    if (game->tick == UINT64_MAX) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    EngineResult validation = fps_feedback_writer_validate(feedback, game->session_generation, game->tick + U64_ONE, FPS_FEEDBACK_MIN_TICK_EVENTS);
    if (validation != ENGINE_RESULT_OK) { return validation; }
    game->tick += U64_ONE;
    game->elapsed_seconds += delta_time;
    EngineResult status = step_player(game, input, delta_time, feedback);
    if (status == ENGINE_RESULT_OK) { status = step_weapons(game, input, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK) { status = step_monsters(game, delta_time, feedback); }
    if (status == ENGINE_RESULT_OK) {
        status = fps_interaction_state_step(&game->interaction, game, input->interact, delta_time, feedback);
    }
    return status;
}
