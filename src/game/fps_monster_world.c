#include "game/fps_monster_world.h"
#include <math.h>
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "math/scalar_ops.h"

EngineResult fps_monster_step_world(FpsMonster *monster, const FpsHospital *hospital,
    const FpsPlayer *player, float delta_time, uint32_t *out_audio, uint32_t *out_damage)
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
    float obstruction = distance;
    bool blocked = false;
    if (distance > FPS_F32_ZERO) {
        EngineResult status = fps_hospital_raycast(hospital, ray3_create(eye, difference), distance, &obstruction, &blocked);
        if (status != ENGINE_RESULT_OK) { return status; }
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
