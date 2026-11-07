#include "game/fps_combat.h"
#include <math.h>
#include "game/fps_audio_defs.h"
#include "game/fps_economy.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_game.h"
#include "game/fps_game_defs.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_surface_query.h"
#include "game/fps_surface_query_defs.h"
#include "game/fps_weapon_defs.h"
#include "math/quat.h"
#include "math/scalar_ops.h"

AABB3 fps_combat_monster_bounds(const FpsMonster *monster)
{
    if (monster == NULL) {
        return aabb3_from_center_extents(vec3_zero(), vec3_zero());
    }
    if (monster->role == FPS_MONSTER_ROLE_TRAINING) {
        Vec3 center = monster->position;
        center.y += FPS_INTERACT_TARGET_HEIGHT * FPS_F32_HALF;
        return aabb3_from_center_extents(center, vec3_create(FPS_INTERACT_TARGET_HALF_W, FPS_INTERACT_TARGET_HEIGHT * FPS_F32_HALF, FPS_INTERACT_TARGET_HALF_W));
    }
    FpsMonsterVisualProfile profile = {0};
    if (fps_monster_visuals_get_profile(monster->monster_kind, &profile) != ENGINE_RESULT_OK) {
        return aabb3_from_center_extents(vec3_zero(), vec3_zero());
    }
    Vec3 center = monster->position;
    center.y += profile.body_height * FPS_F32_HALF;
    return aabb3_from_center_extents(center, vec3_create(profile.body_radius, profile.body_height * FPS_F32_HALF, profile.body_radius));
}

bool fps_combat_monster_back_exposed(const FpsMonster *monster, Vec3 player_position)
{
    Vec3 to_player = vec3_sub(player_position, monster->position);
    to_player.y = FPS_F32_ZERO;
    to_player = vec3_normalize(to_player);
    float yaw = math_deg_to_rad_f32(monster->yaw_degrees);
    Vec3 forward = vec3_create(sinf(yaw), FPS_F32_ZERO, cosf(yaw));
    return vec3_dot(forward, to_player) < -FPS_BACKSTAB_DOT_THRESHOLD;
}

EngineResult fps_combat_trace(const FpsGame *game, FpsCombatHit *out_hit)
{
    if (game == NULL || out_hit == NULL || game->monster_count > FPS_MONSTER_MAX_COUNT ||
        !isfinite(game->player.yaw_degrees) || !isfinite(game->player.pitch_degrees)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsCombatHit hit = {0};
    hit.monster_index = FPS_TARGET_INDEX_NONE;
    Quat ori = (game->interaction.gurney.phase != FPS_GURNEY_PHASE_STANDING) ?
        game->interaction.gurney.camera_orientation :
        quat_from_euler(math_deg_to_rad_f32(game->player.pitch_degrees), math_deg_to_rad_f32(game->player.yaw_degrees), FPS_F32_ZERO);
    Vec3 origin = game->player.position;
    origin.y += game->player.current_eye_height;
    Ray3 ray = ray3_create(origin, quat_rotate_vec3(ori, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)));
    EngineResult status = fps_hospital_raycast(&game->hospital, ray, FPS_MAX_RAY_DIST_DEFAULT,
        &hit.distance, &hit.blocked_by_world);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (uint32_t monster_index = FPS_U32_ZERO; monster_index < game->monster_count; monster_index += FPS_U32_ONE) {
        const FpsMonster *monster = &game->monsters[monster_index];
        float distance = FPS_F32_ZERO;
        if (monster->is_active && ray3_intersect_aabb(ray, fps_combat_monster_bounds(monster), &distance, NULL) && distance < hit.distance) {
            hit.monster_index = (int32_t)monster_index;
            hit.distance = distance;
            hit.is_backstab = fps_combat_monster_back_exposed(monster, game->player.position);
            hit.blocked_by_world = false;
        }
    }
    hit.position = ray3_at(ray, hit.distance);
    *out_hit = hit;
    return ENGINE_RESULT_OK;
}

EngineResult fps_combat_apply_damage(
    FpsGame *game,
    const FpsDamageRequest *request,
    FpsFeedbackWriter *feedback)
{
    if (game == NULL || request == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (request->session_generation != game->session_generation) { return ENGINE_RESULT_OK; }
    if (request->monster_index >= game->monster_count) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsMonster *target = &game->monsters[request->monster_index];
    if (!target->is_active || target->ai_state == FPS_AI_STATE_DEAD) { return ENGINE_RESULT_OK; }
    if (request->target_generation != FPS_U32_ZERO && target->generation != request->target_generation) {
        return ENGINE_RESULT_OK;
    }
    if (request->weapon == FPS_WEAPON_KNIFE) {
        if (target->last_hit_attack_id == (uint32_t)request->source_id) { return ENGINE_RESULT_OK; }
        target->last_hit_attack_id = (uint32_t)request->source_id;
    } else {
        if (target->last_hit_shot_id == request->source_id) { return ENGINE_RESULT_OK; }
        target->last_hit_shot_id = request->source_id;
    }
    uint32_t hurt_audio = FPS_AUDIO_EVENT_NONE;
    EngineResult status = fps_monster_apply_damage(target, request->damage, &hurt_audio);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (target->max_health > FPS_U32_ZERO) {
        engine_result_ignore(fps_ai_perception_apply_damage(
            &target->perception, (float)request->damage / (float)target->max_health));
    }
    if (feedback != NULL) {
        if (hurt_audio != FPS_AUDIO_EVENT_NONE) {
            status = fps_feedback_emit_audio(feedback, hurt_audio, target->position);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        FpsFeedbackEvent dmg_ev = {
            .kind = FPS_FEEDBACK_DAMAGE, .shot_id = request->source_id, .weapon = request->weapon,
            .target = (FpsObjectRef){FPS_SURFACE_NPC, request->monster_index, target->generation, game->session_generation},
            .position = request->hit_position, .damage = request->damage, .health = target->health,
            .killed = !target->is_active, .is_headshot = request->is_headshot};
        status = fps_feedback_emit(feedback, &dmg_ev);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (request->weapon == FPS_WEAPON_KNIFE) {
            FpsFeedbackEvent impact = {
                .kind = FPS_FEEDBACK_IMPACT, .shot_id = request->source_id, .weapon = request->weapon,
                .position = request->hit_position, .normal = request->hit_normal,
                .material = (uint32_t)FPS_MATERIAL_FLESH,
                .target = (FpsObjectRef){FPS_SURFACE_NPC, request->monster_index, target->generation, game->session_generation}};
            status = fps_feedback_emit(feedback, &impact);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    if (!target->is_active && target->role != FPS_MONSTER_ROLE_TRAINING) {
        game->kill_count += FPS_U32_ONE;
        game->progression.summary.total_kills += FPS_U32_ONE;
        uint32_t m_room = FPS_U32_ZERO;
        if (fps_hospital_get_room_by_position(&game->hospital, target->patrol_origin, &m_room) == ENGINE_RESULT_OK &&
            m_room < FPS_HOSPITAL_ROOM_COUNT) {
            FpsObjectiveState ost = {0};
            if (fps_objective_manager_get_state(&game->progression.objectives, m_room, &ost) == ENGINE_RESULT_OK &&
                ost.status == FPS_OBJECTIVE_STATUS_LOCKED) {
                engine_result_ignore(fps_objective_manager_set_status(
                    &game->progression.objectives, m_room, FPS_OBJECTIVE_STATUS_ACTIVE));
            }
            engine_result_ignore(fps_objective_manager_notify_event(
                &game->progression.objectives, FPS_OBJECTIVE_TYPE_KILL_ENCOUNTER, (uint64_t)m_room, FPS_U32_ONE));
            engine_result_ignore(fps_encounter_record_kill(
                &game->encounters[m_room], &game->encounter_descs[m_room], target->monster_kind));
        }
        engine_result_ignore(fps_objective_manager_notify_event(
            &game->progression.objectives, FPS_OBJECTIVE_TYPE_KILL_ENCOUNTER, (uint64_t)FPS_U32_ZERO, FPS_U32_ONE));
        game->score += (target->monster_kind == FPS_MONSTER_TANK) ? FPS_SCORE_KILL_TANK :
            (request->is_backstab ? FPS_SCORE_KILL_BACKSTAB : FPS_SCORE_KILL_NORMAL);
        uint32_t reward = fps_economy_calculate_kill_reward(target->monster_kind, target->max_health, request->is_headshot, request->is_backstab);
        engine_result_ignore(fps_economy_award_cash(&game->player.cash, reward));
    }
    return ENGINE_RESULT_OK;
}
