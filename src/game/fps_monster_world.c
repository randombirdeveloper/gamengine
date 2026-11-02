#include "game/fps_monster_world.h"
#include <math.h>
#include "game/fps_hospital_geometry.h"

EngineResult fps_monster_step_world(FpsMonster *monster, const FpsHospital *hospital,
    const FpsPlayer *player, float delta_time, uint32_t *out_audio, uint32_t *out_damage)
{
    if (monster == NULL || hospital == NULL || player == NULL || out_audio == NULL || out_damage == NULL ||
        !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 eye = monster->position;
    eye.y += FPS_HEIGHT_CROUCH;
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
    EngineResult status = fps_monster_update_ai_visible(monster, player->position,
        player->noise_radius, delta_time, !blocked, out_audio, out_damage);
    if (status == ENGINE_RESULT_OK) {
        status = fps_hospital_check_wall_collision(hospital, monster->position, FPS_F32_HALF, &monster->position);
    }
    return status;
}
