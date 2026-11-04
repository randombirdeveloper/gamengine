#include "game/fps_gurney_interaction.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_surface_query.h"
#include "math/mat4.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static float wrap_angle_delta_deg(float angle_deg, float ref_deg)
{
    float diff = fmodf(angle_deg - ref_deg, FPS_GURNEY_FULL_TURN_DEG);
    if (diff > FPS_GURNEY_HALF_TURN_DEG) { return diff - FPS_GURNEY_FULL_TURN_DEG; }
    if (diff < -FPS_GURNEY_HALF_TURN_DEG) { return diff + FPS_GURNEY_FULL_TURN_DEG; }
    return diff;
}

static Quat camera_quat_from_angles(float yaw_deg, float pitch_deg)
{
    return quat_normalize(quat_from_euler(math_deg_to_rad_f32(pitch_deg), math_deg_to_rad_f32(yaw_deg), FPS_F32_ZERO));
}

static Vec3 gurney_socket_to_world(const FpsHospitalPropInstance *inst, Vec3 local_offset)
{
    Vec3 sc = (inst->scale.x > FPS_F32_ZERO && inst->scale.y > FPS_F32_ZERO && inst->scale.z > FPS_F32_ZERO) ? inst->scale : vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    Mat4 tf = mat4_from_trs(inst->position, quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(inst->yaw_degrees), FPS_F32_ZERO), sc);
    return mat4_transform_vec3(tf, local_offset);
}

EngineResult fps_gurney_profile_default(FpsGurneyProfile *out_profile, float gurney_yaw_deg)
{
    if (out_profile == NULL || !isfinite(gurney_yaw_deg)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_profile = (FpsGurneyProfile){
        .entry_offset = vec3_create(FPS_GURNEY_ENTRY_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
        .lying_offset = vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_EYE_Y, FPS_F32_ZERO),
        .exit_offsets = {vec3_create(FPS_GURNEY_EXIT_LEFT_X, FPS_F32_ZERO, FPS_F32_ZERO), vec3_create(FPS_GURNEY_EXIT_RIGHT_X, FPS_F32_ZERO, FPS_F32_ZERO)},
        .look_yaw_deg = gurney_yaw_deg, .max_yaw_delta_deg = FPS_GURNEY_MAX_YAW_DELTA_DEG,
        .min_pitch_deg = FPS_GURNEY_MIN_PITCH_DEG, .max_pitch_deg = FPS_GURNEY_MAX_PITCH_DEG_CLAMP,
        .approach_duration = FPS_GURNEY_APPROACH_SEC, .lowering_duration = FPS_GURNEY_LOWERING_SEC,
        .rising_duration = FPS_GURNEY_RISING_SEC, .max_reach_distance = FPS_GURNEY_MAX_REACH_M, .exit_probe_radius = FPS_GURNEY_EXIT_RADIUS_M};
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_interaction_init(FpsGurneyInteraction *state)
{
    if (state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *state = (FpsGurneyInteraction){.phase = FPS_GURNEY_PHASE_STANDING, .gurney_index = UINT32_MAX,
        .camera_orientation = quat_identity(), .transition_start_quat = quat_identity(), .transition_target_quat = quat_identity()};
    return fps_gurney_profile_default(&state->profile, FPS_F32_ZERO);
}

bool fps_gurney_interaction_is_active(const FpsGurneyInteraction *state) { return (state != NULL && state->phase != FPS_GURNEY_PHASE_STANDING); }
bool fps_gurney_interaction_locks_movement(const FpsGurneyInteraction *state) { return (state != NULL && state->phase != FPS_GURNEY_PHASE_STANDING); }

static bool los_clear_to_gurney(const FpsHospital *hospital, Vec3 from, Vec3 to, uint32_t gurney_idx)
{
    Vec3 delta = vec3_sub(to, from);
    float dist = vec3_length(delta);
    if (dist <= FPS_INTERACT_LOS_EPSILON) { return true; }
    Ray3 ray = ray3_create(from, vec3_scale(delta, FPS_F32_ONE / dist));
    FpsSurfaceHit hit = {0};
    if (fps_surface_query_ray(hospital, ray, dist - FPS_INTERACT_LOS_EPSILON, &hit) != ENGINE_RESULT_OK || !hit.hit) { return true; }
    return (hit.surface.kind == FPS_SURFACE_PROP && hit.surface.receiver.index == gurney_idx);
}

static bool surface_blocks_point(const FpsHospital *hospital, uint32_t room_idx, Vec3 pt, float radius, uint32_t ignore_prop)
{
    FpsSurfaceList list = {0};
    if (fps_surface_query_room(hospital, room_idx, &list) != ENGINE_RESULT_OK) { return false; }
    for (size_t i = SIZE_ZERO; i < list.count; i += SIZE_ONE) {
        const FpsWorldSurface *surf = &list.entries[i];
        if ((surf->collision_mask & FPS_SURFACE_BLOCK_MOVE) != FPS_U32_ZERO && !(surf->kind == FPS_SURFACE_PROP && surf->receiver.index == ignore_prop) &&
            fps_hinged_object_circle_overlaps_obb(pt, radius, surf->transform, surf->local_bounds)) { return true; }
    }
    return false;
}

bool fps_gurney_check_exit_clear(const FpsHospital *hospital, uint32_t gurney_index, const FpsMonster *monsters, uint32_t monster_count, Vec3 candidate_pos, float radius)
{
    if (hospital == NULL || gurney_index >= hospital->prop_instance_count || !isfinite(candidate_pos.x) || !isfinite(candidate_pos.y) || !isfinite(candidate_pos.z) || !isfinite(radius) || radius <= FPS_F32_ZERO) { return false; }
    uint32_t room_idx = FPS_U32_ZERO;
    if (fps_hospital_get_room_by_position(hospital, candidate_pos, &room_idx) != ENGINE_RESULT_OK || room_idx >= FPS_HOSPITAL_ROOM_COUNT) { return false; }
    const FpsHospitalRoom *room = &hospital->rooms[room_idx];
    if (fabsf(candidate_pos.x - room->center.x) > room->extents.x - radius || fabsf(candidate_pos.z - room->center.z) > room->extents.z - radius) { return false; }
    if (surface_blocks_point(hospital, room_idx, candidate_pos, radius, UINT32_MAX)) { return false; }
    if (monsters != NULL) {
        float min_d = radius + FPS_GURNEY_MONSTER_RADIUS_M, min_sq = min_d * min_d;
        for (uint32_t m = FPS_U32_ZERO; m < monster_count; m += FPS_U32_ONE) {
            if (!monsters[m].is_active || monsters[m].ai_state == FPS_AI_STATE_DEAD) { continue; }
            float dx = candidate_pos.x - monsters[m].position.x, dz = candidate_pos.z - monsters[m].position.z;
            if (dx * dx + dz * dz < min_sq) { return false; }
        }
    }
    const FpsHospitalPropInstance *inst = &hospital->prop_instances[gurney_index];
    Vec3 g_eye = vec3_create(inst->position.x, inst->position.y + FPS_GURNEY_LOS_HEIGHT, inst->position.z);
    Vec3 c_eye = vec3_create(candidate_pos.x, candidate_pos.y + FPS_GURNEY_LOS_HEIGHT, candidate_pos.z);
    return los_clear_to_gurney(hospital, g_eye, c_eye, gurney_index);
}

EngineResult fps_gurney_interaction_start_lie(FpsGurneyInteraction *state, FpsPlayer *player, FpsHospital *hospital, uint32_t gurney_index, uint32_t occupant_generation, bool *out_accepted)
{
    if (state == NULL || player == NULL || hospital == NULL || out_accepted == NULL || gurney_index >= hospital->prop_instance_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_accepted = false;
    FpsHospitalPropInstance *inst = &hospital->prop_instances[gurney_index];
    if (inst->is_despawned || (inst->model_kind != FPS_HOSPITAL_PROP_GURNEY && inst->role_id != FPS_INTERACTABLE_ROLE_GURNEY)) {
        state->last_reason = FPS_INTERACT_REASON_STALE; return ENGINE_RESULT_OK;
    }
    if (state->phase != FPS_GURNEY_PHASE_STANDING || inst->is_occupied) {
        state->last_reason = FPS_INTERACT_REASON_OCCUPIED; return ENGINE_RESULT_OK;
    }
    if (inst->has_gurney_profile) {
        state->profile.entry_offset = inst->entry_offset; state->profile.lying_offset = inst->lying_offset;
        state->profile.exit_offsets[FPS_GURNEY_EXIT_PRIMARY_IDX] = inst->exit_offset_primary;
        state->profile.exit_offsets[FPS_GURNEY_EXIT_SECONDARY_IDX] = inst->exit_offset_secondary;
        state->profile.look_yaw_deg = (fabsf(inst->look_yaw_deg) > MATH_EPSILON_F32) ? inst->look_yaw_deg : inst->yaw_degrees;
        state->profile.max_yaw_delta_deg = (inst->max_yaw_delta_deg > FPS_F32_ZERO) ? inst->max_yaw_delta_deg : state->profile.max_yaw_delta_deg;
        state->profile.max_pitch_deg = (inst->max_pitch_delta_deg > FPS_F32_ZERO) ? inst->max_pitch_delta_deg : state->profile.max_pitch_deg;
    } else if (state->profile.max_reach_distance <= FPS_F32_ZERO) {
        engine_result_ignore(fps_gurney_profile_default(&state->profile, inst->yaw_degrees));
    } else {
        state->profile.look_yaw_deg = inst->yaw_degrees;
    }
    float dx = player->position.x - inst->position.x, dz = player->position.z - inst->position.z;
    if (sqrtf(dx * dx + dz * dz) > state->profile.max_reach_distance) {
        state->last_reason = FPS_INTERACT_REASON_OUT_OF_REACH; return ENGINE_RESULT_OK;
    }
    float sc_y = (inst->scale.y > FPS_F32_ZERO) ? inst->scale.y : FPS_F32_ONE;
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    Vec3 lie_world = gurney_socket_to_world(inst, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO));
    Vec3 lie_eye = vec3_create(lie_world.x, lie_world.y + state->profile.lying_offset.y * sc_y, lie_world.z);
    if (!los_clear_to_gurney(hospital, eye, lie_eye, gurney_index) || surface_blocks_point(hospital, inst->room_index, lie_world, FPS_GURNEY_BODY_RADIUS_M, gurney_index)) {
        state->last_reason = FPS_INTERACT_REASON_OCCLUDED; return ENGINE_RESULT_OK;
    }
    Vec3 e0 = gurney_socket_to_world(inst, state->profile.exit_offsets[FPS_GURNEY_EXIT_PRIMARY_IDX]);
    Vec3 e1 = gurney_socket_to_world(inst, state->profile.exit_offsets[FPS_GURNEY_EXIT_SECONDARY_IDX]);
    Vec3 entry_world = (vec3_length_sq(vec3_sub(player->position, e0)) <= vec3_length_sq(vec3_sub(player->position, e1))) ? e0 : e1;
    uint32_t occ_gen = occupant_generation > FPS_U32_ZERO ? occupant_generation : FPS_U32_ONE;
    inst->is_occupied = true; inst->occupant_generation = occ_gen;
    *state = (FpsGurneyInteraction){.profile = state->profile, .phase = FPS_GURNEY_PHASE_APPROACH,
        .gurney_index = gurney_index, .gurney_generation = inst->generation > FPS_U32_ZERO ? inst->generation : FPS_U32_ONE,
        .occupant_generation = occ_gen, .saved_standing_position = player->position,
        .saved_stance = player->stance, .saved_eye_height = player->current_eye_height,
        .transition_start_pos = player->position, .transition_target_pos = entry_world,
        .transition_start_eye = player->current_eye_height, .transition_target_eye = player->current_eye_height,
        .transition_start_quat = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees),
        .transition_target_quat = camera_quat_from_angles(state->profile.look_yaw_deg, FPS_F32_ZERO),
        .camera_orientation = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees),
        .phase_duration = state->profile.approach_duration, .last_reason = FPS_INTERACT_REASON_OK};
    *out_accepted = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_interaction_request_stand(FpsGurneyInteraction *state, FpsPlayer *player, FpsHospital *hospital, const FpsMonster *monsters, uint32_t monster_count, bool *out_accepted)
{
    if (state == NULL || player == NULL || hospital == NULL || out_accepted == NULL ||
        (monster_count > FPS_U32_ZERO && monsters == NULL)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_accepted = false;
    if (state->phase == FPS_GURNEY_PHASE_STANDING || state->phase == FPS_GURNEY_PHASE_RISING || state->gurney_index >= hospital->prop_instance_count) {
        state->last_reason = FPS_INTERACT_REASON_BUSY; return ENGINE_RESULT_OK;
    }
    const FpsHospitalPropInstance *inst = &hospital->prop_instances[state->gurney_index];
    Vec3 c0 = gurney_socket_to_world(inst, state->profile.exit_offsets[FPS_GURNEY_EXIT_PRIMARY_IDX]);
    Vec3 c1 = gurney_socket_to_world(inst, state->profile.exit_offsets[FPS_GURNEY_EXIT_SECONDARY_IDX]);
    uint32_t order[FPS_GURNEY_EXIT_SOCKET_COUNT] = {FPS_GURNEY_EXIT_PRIMARY_IDX, FPS_GURNEY_EXIT_SECONDARY_IDX};
    if (vec3_length_sq(vec3_sub(state->saved_standing_position, c1)) < vec3_length_sq(vec3_sub(state->saved_standing_position, c0))) {
        order[FPS_GURNEY_EXIT_PRIMARY_IDX] = FPS_GURNEY_EXIT_SECONDARY_IDX; order[FPS_GURNEY_EXIT_SECONDARY_IDX] = FPS_GURNEY_EXIT_PRIMARY_IDX;
    }
    for (uint32_t i = FPS_U32_ZERO; i < FPS_GURNEY_EXIT_SOCKET_COUNT; i += FPS_U32_ONE) {
        uint32_t sock = order[i];
        Vec3 cand = gurney_socket_to_world(inst, state->profile.exit_offsets[sock]);
        if (fps_gurney_check_exit_clear(hospital, state->gurney_index, monsters, monster_count, cand, state->profile.exit_probe_radius)) {
            state->selected_exit_socket = sock;
            state->transition_start_pos = player->position; state->transition_target_pos = cand;
            state->transition_start_eye = player->current_eye_height;
            state->transition_target_eye = state->saved_eye_height > FPS_F32_ZERO ? state->saved_eye_height : FPS_HEIGHT_STAND;
            state->transition_start_quat = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees);
            state->transition_target_quat = camera_quat_from_angles(player->yaw_degrees, FPS_F32_ZERO);
            state->phase = FPS_GURNEY_PHASE_RISING; state->phase_timer = FPS_F32_ZERO; state->phase_duration = state->profile.rising_duration;
            state->exit_blocked = false; state->last_reason = FPS_INTERACT_REASON_OK; *out_accepted = true; return ENGINE_RESULT_OK;
        }
    }
    state->exit_blocked = true; state->last_reason = FPS_INTERACT_REASON_EXIT_BLOCKED;
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_interaction_apply_look(FpsGurneyInteraction *state, FpsPlayer *player, float delta_yaw_deg, float delta_pitch_deg)
{
    if (state == NULL || player == NULL || !isfinite(delta_yaw_deg) || !isfinite(delta_pitch_deg)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (state->phase != FPS_GURNEY_PHASE_LYING) { return ENGINE_RESULT_OK; }
    float rel_yaw = wrap_angle_delta_deg(player->yaw_degrees + delta_yaw_deg, state->profile.look_yaw_deg);
    rel_yaw = math_clamp_f32(rel_yaw, -state->profile.max_yaw_delta_deg, state->profile.max_yaw_delta_deg);
    player->yaw_degrees = state->profile.look_yaw_deg + rel_yaw;
    player->pitch_degrees = math_clamp_f32(player->pitch_degrees + delta_pitch_deg, state->profile.min_pitch_deg, state->profile.max_pitch_deg);
    state->camera_orientation = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees);
    return ENGINE_RESULT_OK;
}

void fps_gurney_interaction_release(FpsGurneyInteraction *state, FpsPlayer *player, FpsHospital *hospital, bool restore_player_pose)
{
    if (state == NULL) { return; }
    if (hospital != NULL && state->gurney_index < hospital->prop_instance_count) {
        FpsHospitalPropInstance *inst = &hospital->prop_instances[state->gurney_index];
        if (inst->occupant_generation == state->occupant_generation) { inst->is_occupied = false; inst->occupant_generation = FPS_U32_ZERO; }
    }
    if (restore_player_pose && player != NULL && state->phase != FPS_GURNEY_PHASE_STANDING) {
        uint32_t ev = FPS_AUDIO_EVENT_NONE;
        player->position = state->saved_standing_position;
        engine_result_ignore(fps_player_set_stance(player, state->saved_stance, &ev));
        if (state->saved_eye_height > FPS_F32_ZERO) { player->current_eye_height = state->saved_eye_height; }
    }
    engine_result_ignore(fps_gurney_interaction_init(state));
}

EngineResult fps_gurney_interaction_step(
    FpsGurneyInteraction *state, FpsPlayer *player, FpsHospital *hospital, const FpsMonster *monsters, uint32_t monster_count,
    bool is_paused, bool is_dead, float delta_time, uint32_t *out_audio_event)
{
    if (state == NULL || player == NULL || hospital == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_NONE; }
    if (state->phase == FPS_GURNEY_PHASE_STANDING) { return ENGINE_RESULT_OK; }
    if (is_dead || state->gurney_index >= hospital->prop_instance_count) {
        fps_gurney_interaction_release(state, player, hospital, false); return ENGINE_RESULT_OK;
    }
    const FpsHospitalPropInstance *inst = &hospital->prop_instances[state->gurney_index];
    uint32_t cgen = inst->generation > FPS_U32_ZERO ? inst->generation : FPS_U32_ONE;
    if (inst->is_despawned || cgen != state->gurney_generation || inst->occupant_generation != state->occupant_generation) {
        fps_gurney_interaction_release(state, player, hospital, true); return ENGINE_RESULT_OK;
    }
    if (is_paused || delta_time == FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    float sc_y = (inst->scale.y > FPS_F32_ZERO) ? inst->scale.y : FPS_F32_ONE;
    float lie_eye_h = state->profile.lying_offset.y * sc_y;
    Vec3 lie_world = gurney_socket_to_world(inst, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO));
    if (state->phase == FPS_GURNEY_PHASE_LYING) {
        player->position = lie_world; player->current_eye_height = lie_eye_h;
        state->viewmodel_lower_weight = FPS_F32_ONE;
        state->camera_orientation = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees);
        return ENGINE_RESULT_OK;
    }
    state->phase_timer += delta_time;
    float dur = state->phase_duration > FPS_F32_ZERO ? state->phase_duration : FPS_GURNEY_APPROACH_SEC;
    float t = math_smoothstep_f32(FPS_F32_ZERO, FPS_F32_ONE, math_clamp_f32(state->phase_timer / dur, FPS_F32_ZERO, FPS_F32_ONE));
    player->position = vec3_lerp(state->transition_start_pos, state->transition_target_pos, t);
    player->current_eye_height = math_lerp_f32(state->transition_start_eye, state->transition_target_eye, t);
    state->camera_orientation = quat_slerp(state->transition_start_quat, state->transition_target_quat, t);
    if (state->phase == FPS_GURNEY_PHASE_APPROACH) {
        state->viewmodel_lower_weight = t * FPS_F32_HALF;
        if (state->phase_timer >= dur) {
            float rem = state->phase_timer - dur;
            state->phase = FPS_GURNEY_PHASE_LOWERING; state->phase_timer = FPS_F32_ZERO;
            state->phase_duration = state->profile.lowering_duration;
            state->transition_start_pos = state->transition_target_pos; state->transition_target_pos = lie_world;
            state->transition_start_eye = state->transition_target_eye; state->transition_target_eye = lie_eye_h;
            state->transition_start_quat = state->transition_target_quat;
            state->transition_target_quat = camera_quat_from_angles(state->profile.look_yaw_deg, FPS_F32_ZERO);
            if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_PRONE; }
            if (rem > FPS_F32_ZERO) { return fps_gurney_interaction_step(state, player, hospital, monsters, monster_count, is_paused, is_dead, rem, NULL); }
        }
    } else if (state->phase == FPS_GURNEY_PHASE_LOWERING) {
        state->viewmodel_lower_weight = FPS_F32_HALF + t * FPS_F32_HALF;
        if (state->phase_timer >= dur) {
            state->phase = FPS_GURNEY_PHASE_LYING; state->phase_timer = FPS_F32_ZERO;
            player->position = lie_world; player->current_eye_height = lie_eye_h;
            player->yaw_degrees = state->profile.look_yaw_deg; player->pitch_degrees = FPS_F32_ZERO;
            state->viewmodel_lower_weight = FPS_F32_ONE;
        }
    } else if (state->phase == FPS_GURNEY_PHASE_RISING) {
        state->viewmodel_lower_weight = FPS_F32_ONE - t;
        if (state->phase_timer >= dur) {
            bool ok = fps_gurney_check_exit_clear(hospital, state->gurney_index, monsters, monster_count, state->transition_target_pos, state->profile.exit_probe_radius);
            if (!ok) {
                uint32_t alt = (state->selected_exit_socket == FPS_GURNEY_EXIT_PRIMARY_IDX) ? FPS_GURNEY_EXIT_SECONDARY_IDX : FPS_GURNEY_EXIT_PRIMARY_IDX;
                Vec3 alt_c = gurney_socket_to_world(inst, state->profile.exit_offsets[alt]);
                if (fps_gurney_check_exit_clear(hospital, state->gurney_index, monsters, monster_count, alt_c, state->profile.exit_probe_radius)) {
                    state->selected_exit_socket = alt; state->transition_target_pos = alt_c; ok = true;
                }
            }
            if (ok) {
                Vec3 fpos = state->transition_target_pos; uint32_t s_st = state->saved_stance; float s_eye = state->saved_eye_height;
                uint32_t st_ev = FPS_AUDIO_EVENT_NONE;
                fps_gurney_interaction_release(state, player, hospital, false);
                player->position = fpos;
                engine_result_ignore(fps_player_set_stance(player, s_st, &st_ev));
                if (s_eye > FPS_F32_ZERO) { player->current_eye_height = s_eye; }
                if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_STEP_WALK; }
            } else {
                state->phase = FPS_GURNEY_PHASE_LYING; state->phase_timer = FPS_F32_ZERO;
                state->exit_blocked = true; state->last_reason = FPS_INTERACT_REASON_EXIT_BLOCKED;
                state->viewmodel_lower_weight = FPS_F32_ONE;
                player->position = lie_world; player->current_eye_height = lie_eye_h;
                state->camera_orientation = camera_quat_from_angles(player->yaw_degrees, player->pitch_degrees);
            }
        }
    }
    return ENGINE_RESULT_OK;
}
