#include "game/fps_game_interpolation.h"
#include <math.h>
#include "game/fps_game_module_types.h"
#include "math/scalar_ops.h"

static float interpolate_yaw(float previous, float current, float alpha)
{
    float difference = math_rad_to_deg_f32(math_wrap_angle_f32(math_deg_to_rad_f32(current - previous)));
    return previous + difference * alpha;
}

EngineResult fps_game_interpolate_state(const FpsRenderSnapshot *previous, const FpsRenderSnapshot *current, float alpha, FpsRenderSnapshot *out_render)
{
    if (previous == NULL || current == NULL || out_render == NULL || out_render == previous || out_render == current ||
        !isfinite(alpha) || alpha < FPS_F32_ZERO || alpha > FPS_F32_ONE || current->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_render = *current;
    if (previous->session_generation != current->session_generation || current->is_paused || current->is_game_over || current->is_victory) { return ENGINE_RESULT_OK; }
    out_render->player.position = vec3_lerp(previous->player.position, current->player.position, alpha);
    out_render->player.yaw_degrees = interpolate_yaw(previous->player.yaw_degrees, current->player.yaw_degrees, alpha);
    out_render->player.pitch_degrees = math_lerp_f32(previous->player.pitch_degrees, current->player.pitch_degrees, alpha);
    out_render->player.current_eye_height = math_lerp_f32(previous->player.current_eye_height, current->player.current_eye_height, alpha);
    out_render->weapons.aim.blend = math_lerp_f32(previous->weapons.aim.blend, current->weapons.aim.blend, alpha);
    out_render->elapsed_seconds = math_lerp_f32(previous->elapsed_seconds, current->elapsed_seconds, alpha);
    for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
        if (previous->hospital.doors[d].generation == current->hospital.doors[d].generation &&
            (previous->hospital.doors[d].is_moving || current->hospital.doors[d].is_moving)) {
            out_render->hospital.doors[d].current_angle_deg = math_lerp_f32(
                previous->hospital.doors[d].current_angle_deg, current->hospital.doors[d].current_angle_deg, alpha);
        }
    }
    uint32_t prop_count = current->hospital.prop_instance_count < previous->hospital.prop_instance_count ?
        current->hospital.prop_instance_count : previous->hospital.prop_instance_count;
    for (uint32_t p = FPS_U32_ZERO; p < prop_count && p < FPS_HOSPITAL_PROP_INSTANCE_CAPACITY; p += FPS_U32_ONE) {
        if (previous->hospital.prop_instances[p].generation == current->hospital.prop_instances[p].generation &&
            (previous->hospital.prop_instances[p].is_moving || current->hospital.prop_instances[p].is_moving)) {
            out_render->hospital.prop_instances[p].position = vec3_lerp(
                previous->hospital.prop_instances[p].position, current->hospital.prop_instances[p].position, alpha);
            out_render->hospital.prop_instances[p].yaw_degrees = interpolate_yaw(
                previous->hospital.prop_instances[p].yaw_degrees, current->hospital.prop_instances[p].yaw_degrees, alpha);
            out_render->hospital.prop_instances[p].rotation = quat_slerp(
                previous->hospital.prop_instances[p].rotation, current->hospital.prop_instances[p].rotation, alpha);
        }
    }
    if (previous->monster_count != current->monster_count) { return ENGINE_RESULT_OK; }
    for (uint32_t index = FPS_U32_ZERO; index < current->monster_count; index += FPS_U32_ONE) {
        if (previous->monsters[index].generation != current->monsters[index].generation ||
            previous->monsters[index].is_active != current->monsters[index].is_active) { continue; }
        if (previous->monsters[index].animation.anim_state == current->monsters[index].animation.anim_state &&
            current->monsters[index].animation.anim_time >= previous->monsters[index].animation.anim_time) {
            out_render->monsters[index].animation.anim_time = math_lerp_f32(previous->monsters[index].animation.anim_time,
                current->monsters[index].animation.anim_time, alpha);
        }
        out_render->monsters[index].position = vec3_lerp(previous->monsters[index].position, current->monsters[index].position, alpha);
        out_render->monsters[index].yaw_degrees = interpolate_yaw(previous->monsters[index].yaw_degrees, current->monsters[index].yaw_degrees, alpha);
    }
    return ENGINE_RESULT_OK;
}

void fps_game_module_set_frame_clock(FpsGameModule *module, uint64_t frame_id, float frame_delta_time)
{
    if (module != NULL && module->gpu_view != NULL && isfinite(frame_delta_time) && frame_delta_time >= FPS_F32_ZERO) {
        fps_gpu_view_set_frame_clock(module->gpu_view, frame_id, frame_delta_time);
    }
}

void fps_game_module_set_render_alpha(FpsGameModule *module, float alpha)
{
    if (module != NULL && isfinite(alpha)) { module->render_alpha = math_clamp_f32(alpha, FPS_F32_ZERO, FPS_F32_ONE); }
}

const FpsRenderSnapshot *fps_game_module_render_state(FpsGameModule *module)
{
    if (module == NULL || module->game == NULL) { return NULL; }
    EngineResult status = fps_render_snapshot_capture(module->game, &module->current_snapshot);
    if (status != ENGINE_RESULT_OK) { return NULL; }
    if (!module->has_previous_state) { return &module->current_snapshot; }
    status = fps_game_interpolate_state(&module->previous_snapshot, &module->current_snapshot,
        module->render_alpha, &module->render_snapshot);
    return status == ENGINE_RESULT_OK ? &module->render_snapshot : &module->current_snapshot;
}
