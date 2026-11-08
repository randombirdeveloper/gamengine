#include "game/fps_monster_hearing.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_gurney_mobility_defs.h"
#include "math/scalar_ops.h"

static EngineResult listen_gurney(const FpsGame *game, FpsMonster *monster)
{
    const FpsGurneyMobility *sound = &game->gurney_mobility;
    if (sound->sound_kind == FPS_GURNEY_MOBILITY_SOUND_NONE || sound->sound_seconds <= FPS_F32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    Vec3 delta = vec3_sub(sound->sound_origin, monster->position);
    float distance = vec3_length(delta);
    float radius = sound->sound_radius * monster->hearing_sensitivity;
    if (distance > radius || radius <= FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    Vec3 investigate = sound->sound_origin;
    float uncertainty = game->interaction_tuning.tactical.uncertainty_radius * FPS_F32_HALF;
    float angle = math_deg_to_rad_f32(monster->yaw_degrees) + (float)monster->generation;
    investigate.x += cosf(angle) * uncertainty;
    investigate.z += sinf(angle) * uncertainty;
    investigate.y = monster->position.y;
    monster->perception.investigate_pos = investigate;
    monster->perception.last_seen_target_pos = investigate;
    monster->perception.memory_timer = game->interaction_tuning.tactical.search_seconds;
    monster->perception.state = FPS_AI_STATE_INVESTIGATE;
    monster->ai_state = FPS_AI_STATE_INVESTIGATE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_hearing_listen(FpsGame *game, FpsMonster *monster, float delta_time)
{
    if (game == NULL || monster == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult gurney_status = listen_gurney(game, monster);
    if (gurney_status != ENGINE_RESULT_OK) { return gurney_status; }
    const FpsNoiseField *noise = &game->noise_field;
    const FpsTacticalTuning *tuning = &game->interaction_tuning.tactical;
    if (!game->has_interaction_tuning || noise->rapid_shot_counter < noise->required_shots ||
        noise->seconds_since_shot > delta_time || noise->accumulated_noise < FPS_NOISE_FRENZY_THRESHOLD) {
        return ENGINE_RESULT_OK;
    }
    Vec3 origin = noise->last_noise_origin;
    FpsMonsterVisualProfile profile = {0};
    EngineResult profile_status = fps_monster_visuals_get_profile(monster->monster_kind, &profile);
    if (profile_status != ENGINE_RESULT_OK) { return profile_status; }
    Vec3 eye = monster->position;
    eye.y += profile.eye_height;
    Vec3 difference = vec3_sub(origin, eye);
    float distance = vec3_length(difference);
    if (distance <= FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    float obstruction = distance;
    bool blocked = false;
    Ray3 ray = ray3_create(eye, difference);
    EngineResult status = fps_hospital_raycast(&game->hospital, ray, distance, &obstruction, &blocked);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (fps_build_wall_raycast(&game->build_walls, ray, distance, &obstruction, NULL) == ENGINE_RESULT_OK) { blocked = true; }
    float radius = tuning->hearing_radius * monster->hearing_sensitivity;
    if (blocked) { radius *= FPS_F32_ONE - monster->perception.tuning.wall_sound_damping; }
    if (distance > radius || radius <= FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    float uncertainty = blocked || distance > radius * tuning->clear_sound_ratio ? tuning->uncertainty_radius : FPS_F32_ZERO;
    float angle = math_deg_to_rad_f32(monster->yaw_degrees) + (float)monster->monster_kind;
    origin.x += cosf(angle) * uncertainty;
    origin.z += sinf(angle) * uncertainty;
    origin.y = monster->position.y;
    Vec3 resolved = origin;
    status = fps_hospital_check_wall_collision(&game->hospital, origin, monster->nav_path.agent_radius, &resolved);
    if (status != ENGINE_RESULT_OK) { return status; }
    monster->perception.investigate_pos = resolved;
    monster->perception.last_seen_target_pos = resolved;
    monster->perception.memory_timer = tuning->search_seconds;
    monster->perception.state = FPS_AI_STATE_INVESTIGATE;
    monster->perception.is_frenzy = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_hearing_move(FpsMonster *monster, const FpsHospital *hospital, float delta_time)
{
    if (monster == NULL || hospital == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (monster->perception.memory_timer <= FPS_F32_ZERO) {
        monster->perception.is_frenzy = false;
        monster->perception.state = FPS_AI_STATE_IDLE;
        monster->ai_state = FPS_AI_STATE_IDLE;
        return ENGINE_RESULT_OK;
    }
    monster->ai_state = FPS_AI_STATE_INVESTIGATE;
    Vec3 previous = monster->position;
    Vec3 target = monster->perception.investigate_pos;
    EngineResult status = fps_monster_nav_update_path(&monster->nav_path, hospital, previous, target, hospital->nav_revision);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 direction = vec3_zero();
    bool arrived = false;
    status = fps_monster_nav_get_direction(&monster->nav_path, previous, delta_time, &direction, &arrived);
    if (status != ENGINE_RESULT_OK || arrived) { return status; }
    float step = fminf(monster->move_speed * delta_time, vec3_distance(previous, target));
    Vec3 next = vec3_add(previous, vec3_scale(direction, step));
    monster->yaw_degrees = math_rad_to_deg_f32(atan2f(direction.x, direction.z));
    return fps_hospital_resolve_movement(hospital, previous, next, monster->nav_path.agent_radius, &monster->position);
}
