#include "game/fps_monster_world.h"
#include <math.h>
#include "game/fps_monster_hearing.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "math/scalar_ops.h"

static bool is_world_ray_occluded(Vec3 from, Vec3 to, void *user_context)
{
    (void)from;
    (void)to;
    return user_context != NULL ? *(const bool *)user_context : false;
}

EngineResult fps_monster_step_world_walls(FpsMonster *monster, const FpsHospital *hospital,
    const FpsBuildWallManager *build_walls, const FpsPlayer *player, float delta_time, uint32_t *out_audio, uint32_t *out_damage)
{
    if (monster == NULL || hospital == NULL || player == NULL || out_audio == NULL || out_damage == NULL ||
        !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (monster->blindness.is_blind) {
        monster->blindness.remaining_seconds -= delta_time;
        if (monster->blindness.remaining_seconds <= FPS_F32_ZERO) {
            monster->blindness.is_blind = false;
            monster->blindness.remaining_seconds = FPS_F32_ZERO;
        }
    }
    FpsMonsterVisualProfile profile = {0};
    EngineResult profile_status = fps_monster_visuals_get_profile(monster->monster_kind, &profile);
    if (profile_status != ENGINE_RESULT_OK) { return profile_status; }
    if (monster->nav_path.agent_radius != profile.body_radius) {
        profile_status = fps_monster_nav_invalidate(&monster->nav_path);
        if (profile_status != ENGINE_RESULT_OK) { return profile_status; }
        monster->nav_path.agent_radius = profile.body_radius;
    }
    Vec3 eye = monster->position;
    eye.y += profile.eye_height;
    Vec3 target = player->position;
    target.y += player->current_eye_height;
    Vec3 difference = vec3_sub(target, eye);
    float distance = vec3_length(difference);
    float effective_noise = player->noise_radius * monster->hearing_sensitivity;
    bool needs_los_check = monster->ai_state == FPS_AI_STATE_CHASE ||
        monster->ai_state == FPS_AI_STATE_ATTACK ||
        distance <= monster->detection_radius ||
        (effective_noise > FPS_F32_ZERO && distance <= effective_noise);
    float obstruction = distance;
    bool blocked = !needs_los_check;
    if (needs_los_check && distance > FPS_F32_ZERO) {
        Ray3 ray = ray3_create(eye, difference);
        EngineResult status = fps_hospital_raycast(hospital, ray, distance, &obstruction, &blocked);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (!blocked && build_walls != NULL && fps_build_wall_raycast(build_walls, ray, distance, &obstruction, NULL) == ENGINE_RESULT_OK) {
            blocked = true;
        }
    }
    monster->perception.eye_position = eye;
    float yaw_rad = math_deg_to_rad_f32(monster->yaw_degrees);
    monster->perception.forward_dir = vec3_create(sinf(yaw_rad), FPS_F32_ZERO, cosf(yaw_rad));
    monster->perception.tuning.sight_range = monster->detection_radius;
    if (!monster->perception.is_in_dark && player->noise_radius > FPS_F32_ZERO) {
        FpsAiStimulus stim = {player->position, effective_noise, blocked ? FPS_U32_ONE : FPS_U32_ZERO, true};
        engine_result_ignore(fps_ai_perception_submit_sound(&monster->perception, &stim));
    }
    engine_result_ignore(fps_ai_perception_update(&monster->perception, target, delta_time, is_world_ray_occluded, &blocked));
    if (monster->perception.is_in_dark) {
        *out_audio = FPS_AUDIO_EVENT_NONE;
        *out_damage = FPS_U32_ZERO;
        if (monster->perception.memory_timer > FPS_F32_ZERO && !blocked && !monster->blindness.is_blind &&
            vec3_distance(monster->position, player->position) <= monster->attack_range) {
            monster->attack_timer -= delta_time;
            if (monster->attack_timer <= FPS_F32_ZERO) {
                *out_damage = monster->damage;
                *out_audio = FPS_AUDIO_EVENT_MONSTER_ATTACK;
                monster->attack_timer = monster->attack_cooldown;
            }
        }
        EngineResult hearing_status = fps_monster_hearing_move(monster, hospital, delta_time);
        bool unused_damage = false;
        bool unused_score = false;
        if (hearing_status == ENGINE_RESULT_OK) {
            hearing_status = fps_monster_anim_update(&monster->anim_ctrl, monster->ai_state, delta_time,
                false, &unused_damage, &unused_score);
        }
        return hearing_status;
    }
    bool attack_advanced = monster->ai_state == FPS_AI_STATE_ATTACK;
    Vec3 previous_position = monster->position;
    EngineResult status = fps_monster_update_ai_visible(monster, player->position,
        player->noise_radius, delta_time, !blocked, out_audio, out_damage);
    if (status == ENGINE_RESULT_OK && blocked && monster->ai_state == FPS_AI_STATE_CHASE) {
        uint32_t rev = hospital->nav_revision > FPS_U32_ZERO ? hospital->nav_revision : FPS_MONSTER_NAV_REVISION_INIT;
        status = fps_monster_nav_update_path(&monster->nav_path, hospital, previous_position,
            player->position, rev);
        if (status == ENGINE_RESULT_OK) {
            monster->position = previous_position;
            Vec3 nav_dir = vec3_zero();
            bool arrived = false;
            status = fps_monster_nav_get_direction(&monster->nav_path, previous_position, delta_time, &nav_dir, &arrived);
            if (status == ENGINE_RESULT_OK && !arrived) {
                float step = monster->move_speed * delta_time;
                monster->position = vec3_add(previous_position, vec3_scale(nav_dir, step));
                monster->yaw_degrees = math_rad_to_deg_f32(atan2f(nav_dir.x, nav_dir.z));
            }
        }
    }
    if (status == ENGINE_RESULT_OK && !attack_advanced) {
        bool unused_damage = false;
        bool unused_score = false;
        status = fps_monster_anim_update(&monster->anim_ctrl, monster->ai_state, delta_time, false, &unused_damage, &unused_score);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_hospital_resolve_movement(hospital, previous_position, monster->position, profile.body_radius, &monster->position);
    }
    return status;
}

EngineResult fps_monster_step_world(FpsMonster *monster, const FpsHospital *hospital,
    const FpsPlayer *player, float delta_time, uint32_t *out_audio, uint32_t *out_damage)
{
    return fps_monster_step_world_walls(monster, hospital, NULL, player, delta_time, out_audio, out_damage);
}
