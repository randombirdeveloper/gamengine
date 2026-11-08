#include "game/fps_hand_interaction.h"
#include <math.h>
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_surface_query.h"
#include "math/scalar_ops.h"

EngineResult fps_hand_interaction_init(FpsHandInteraction *hand)
{
    FpsHandTuning tuning = {
        FPS_HAND_DURATION_REACH, FPS_HAND_DURATION_GRASP,
        FPS_HAND_DURATION_MOVE_LEAF, FPS_HAND_DURATION_LOCKED_JIGGLE,
        FPS_HAND_DURATION_RELEASE
    };
    return fps_hand_interaction_init_with_tuning(hand, &tuning);
}

EngineResult fps_hand_interaction_init_with_tuning(
    FpsHandInteraction *hand, const FpsHandTuning *tuning)
{
    if (hand == NULL || tuning == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsHandInteraction zero_hand = {0};
    *hand = zero_hand;
    hand->tuning = *tuning;
    hand->handle_world_rotation = quat_identity();
    return ENGINE_RESULT_OK;
}

static void reset_hand(FpsHandInteraction *hand)
{
    FpsHandTuning tuning = hand->tuning;
    if (tuning.reach_seconds <= FPS_F32_ZERO
        || tuning.grasp_seconds <= FPS_F32_ZERO
        || tuning.move_leaf_seconds <= FPS_F32_ZERO
        || tuning.locked_jiggle_seconds <= FPS_F32_ZERO
        || tuning.release_seconds <= FPS_F32_ZERO) {
        engine_result_ignore(fps_hand_interaction_init(hand));
    } else {
        engine_result_ignore(fps_hand_interaction_init_with_tuning(hand, &tuning));
    }
}

void fps_hand_interaction_cancel(FpsHandInteraction *hand)
{
    if (hand == NULL) { return; }
    reset_hand(hand);
}

int32_t fps_hand_interaction_select_open_direction(
    Vec3 player_position, Vec3 hinge_parent_position, float hinge_parent_yaw_deg)
{
    float yaw_rad = math_deg_to_rad_f32(hinge_parent_yaw_deg);
    Vec3 normal = vec3_create(sinf(yaw_rad), FPS_F32_ZERO, cosf(yaw_rad));
    Vec3 to_player = vec3_sub(player_position, hinge_parent_position);
    float side = vec3_dot(to_player, normal);
    return (side < FPS_F32_ZERO) ? FPS_HINGE_DIR_NEGATIVE : FPS_HINGE_DIR_POSITIVE;
}

static bool door_is_along_x(const FpsHospitalDoor *door)
{
    float rem = fmodf(fabsf(door->yaw_degrees), FPS_DOOR_AXIS_HALF_TURN_DEG);
    return fabsf(rem - FPS_DOOR_AXIS_RIGHT_ANGLE_DEG) > FPS_DOOR_AXIS_THRESHOLD_DEG;
}

static bool resolve_target_pose(
    const FpsHandInteraction *hand, const FpsHospital *hospital,
    FpsHingedObjectState *out_state, FpsHingedPose *out_pose)
{
    if (hand->target_kind == FPS_HAND_TARGET_DOOR) {
        if (hand->target_index >= FPS_HOSPITAL_DOOR_COUNT) { return false; }
        const FpsHospitalDoor *door = &hospital->doors[hand->target_index];
        uint32_t gen = door->generation > FPS_U32_ZERO ? door->generation : FPS_U32_ONE;
        if (door->is_despawned || gen != hand->target_generation) { return false; }
        bool along_x = door_is_along_x(door);
        return (fps_hinged_object_from_door(door, along_x, hospital->rooms[FPS_U32_ZERO].extents.y > FPS_F32_ZERO ? hospital->rooms[FPS_U32_ZERO].extents.y : FPS_ROOM_EXTENTS_Y, out_state) == ENGINE_RESULT_OK &&
                fps_hinged_object_compute_pose(out_state, out_pose) == ENGINE_RESULT_OK);
    }
    if (hand->target_kind == FPS_HAND_TARGET_PROP) {
        if (hand->target_index >= hospital->prop_instance_count) { return false; }
        const FpsHospitalPropInstance *prop = &hospital->prop_instances[hand->target_index];
        uint32_t gen = prop->generation > FPS_U32_ZERO ? prop->generation : FPS_U32_ONE;
        if (prop->is_despawned || gen != hand->target_generation) { return false; }
        return (fps_hinged_object_from_prop(prop, out_state) == ENGINE_RESULT_OK &&
                fps_hinged_object_compute_pose(out_state, out_pose) == ENGINE_RESULT_OK);
    }
    return false;
}

static void solve_player_arm_ik(FpsHandInteraction *hand, const FpsPlayer *player)
{
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    Quat cam_rot = quat_from_euler(math_deg_to_rad_f32(player->pitch_degrees), math_deg_to_rad_f32(player->yaw_degrees), FPS_F32_ZERO);
    Vec3 root = vec3_add(eye, quat_rotate_vec3(cam_rot, vec3_create(FPS_HAND_SHOULDER_OFFSET_X, FPS_HAND_SHOULDER_OFFSET_Y, FPS_HAND_SHOULDER_OFFSET_Z)));
    Vec3 mid = vec3_add(eye, quat_rotate_vec3(cam_rot, vec3_create(FPS_HAND_ELBOW_OFFSET_X, FPS_HAND_ELBOW_OFFSET_Y, FPS_HAND_ELBOW_OFFSET_Z)));
    Vec3 end = vec3_add(eye, quat_rotate_vec3(cam_rot, vec3_create(FPS_HAND_WRIST_OFFSET_X, FPS_HAND_WRIST_OFFSET_Y, FPS_HAND_WRIST_OFFSET_Z)));
    Vec3 pole = quat_rotate_vec3(cam_rot, vec3_create(-FPS_F32_HALF, -FPS_F32_ONE, FPS_F32_ZERO));
    TwoBoneIkChain chain = {0};
    if (two_bone_ik_init_chain(&chain, root, mid, end) == ENGINE_RESULT_OK) {
        TwoBoneIkTarget tgt = { hand->handle_world_target, pole, hand->handle_world_rotation, hand->ik_weight };
        engine_result_ignore(two_bone_ik_solve(&chain, &tgt, &hand->ik_result));
    }
}

static bool can_reach_handle(
    const FpsPlayer *player, const FpsHospital *hospital, Vec3 handle_pos,
    uint32_t self_surface_kind, uint32_t self_idx)
{
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    Vec3 diff = vec3_sub(handle_pos, eye);
    float dist = vec3_length(diff);
    if (dist > FPS_HAND_MAX_START_DIST) { return false; }
    if (dist <= MATH_EPSILON_F32) { return true; }
    Ray3 ray = ray3_create(eye, vec3_scale(diff, FPS_F32_ONE / dist));
    FpsSurfaceHit hit = {0};
    if (fps_surface_query_ray(hospital, ray, dist - MATH_EPSILON_F32, &hit) != ENGINE_RESULT_OK || !hit.hit) {
        return true;
    }
    return ((uint32_t)hit.surface.kind == self_surface_kind && hit.surface.receiver.index == self_idx);
}

EngineResult fps_hand_interaction_start_door(
    FpsHandInteraction *hand, const FpsPlayer *player, FpsHospital *hospital,
    uint32_t door_index, bool *out_accepted)
{
    if (hand == NULL || player == NULL || hospital == NULL || out_accepted == NULL || door_index >= FPS_HOSPITAL_DOOR_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_accepted = false;
    FpsHospitalDoor *door = &hospital->doors[door_index];
    if (door->is_despawned) { return ENGINE_RESULT_OK; }
    bool along_x = door_is_along_x(door);
    FpsHingedObjectState st = {0};
    FpsHingedPose pose = {0};
    if (fps_hinged_object_from_door(door, along_x, hospital->rooms[FPS_U32_ZERO].extents.y > FPS_F32_ZERO ? hospital->rooms[FPS_U32_ZERO].extents.y : FPS_ROOM_EXTENTS_Y, &st) != ENGINE_RESULT_OK ||
        fps_hinged_object_compute_pose(&st, &pose) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!can_reach_handle(player, hospital, pose.handle_world_position, (uint32_t)FPS_SURFACE_DOOR, door_index)) {
        return ENGINE_RESULT_OK;
    }
    reset_hand(hand);
    hand->phase = FPS_HAND_PHASE_REACHING;
    hand->target_kind = FPS_HAND_TARGET_DOOR;
    hand->target_index = door_index;
    hand->target_generation = door->generation > FPS_U32_ZERO ? door->generation : FPS_U32_ONE;
    hand->phase_duration = hand->tuning.reach_seconds;
    hand->has_active_target = true;
    hand->handle_world_target = pose.handle_world_position;
    hand->handle_world_rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(st.parent_yaw_deg + st.current_angle_deg), FPS_F32_ZERO);
    hand->chosen_open_direction = fps_hand_interaction_select_open_direction(player->position, st.parent_position, st.parent_yaw_deg);
    hand->is_locked_probe = door->is_locked;
    door->open_direction = hand->chosen_open_direction;
    solve_player_arm_ik(hand, player);
    *out_accepted = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hand_interaction_start_prop(
    FpsHandInteraction *hand, const FpsPlayer *player, FpsHospital *hospital,
    uint32_t prop_index, bool *out_accepted)
{
    if (hand == NULL || player == NULL || hospital == NULL || out_accepted == NULL || prop_index >= hospital->prop_instance_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_accepted = false;
    FpsHospitalPropInstance *prop = &hospital->prop_instances[prop_index];
    if (prop->is_despawned) { return ENGINE_RESULT_OK; }
    FpsHingedObjectState st = {0};
    FpsHingedPose pose = {0};
    if (fps_hinged_object_from_prop(prop, &st) != ENGINE_RESULT_OK ||
        fps_hinged_object_compute_pose(&st, &pose) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!can_reach_handle(player, hospital, pose.handle_world_position, (uint32_t)FPS_SURFACE_PROP, prop_index)) {
        return ENGINE_RESULT_OK;
    }
    reset_hand(hand);
    hand->phase = FPS_HAND_PHASE_REACHING;
    hand->target_kind = FPS_HAND_TARGET_PROP;
    hand->target_index = prop_index;
    hand->target_generation = prop->generation > FPS_U32_ZERO ? prop->generation : FPS_U32_ONE;
    hand->phase_duration = hand->tuning.reach_seconds;
    hand->has_active_target = true;
    hand->handle_world_target = pose.handle_world_position;
    hand->handle_world_rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(st.parent_yaw_deg + st.current_angle_deg), FPS_F32_ZERO);
    hand->chosen_open_direction = (prop->open_direction != I32_ZERO) ? prop->open_direction :
        fps_hand_interaction_select_open_direction(player->position, st.parent_position, st.parent_yaw_deg);
    prop->open_direction = hand->chosen_open_direction;
    solve_player_arm_ik(hand, player);
    *out_accepted = true;
    return ENGINE_RESULT_OK;
}

static void enter_release_phase(FpsHandInteraction *hand, uint32_t *out_audio)
{
    hand->phase = FPS_HAND_PHASE_RELEASING;
    hand->phase_timer = FPS_F32_ZERO;
    hand->phase_duration = hand->tuning.release_seconds;
    hand->grasp_latched = false;
    if (out_audio != NULL && *out_audio == FPS_AUDIO_EVENT_NONE) {
        *out_audio = FPS_AUDIO_EVENT_STEP_SNEAK;
    }
}

EngineResult fps_hand_interaction_step(
    FpsHandInteraction *hand, const FpsPlayer *player, FpsHospital *hospital,
    bool target_still_focused, bool is_paused, bool is_player_dead,
    float delta_time, uint32_t *out_audio_event)
{
    if (hand == NULL || player == NULL || hospital == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_NONE; }
    if (is_player_dead || player->health == FPS_U32_ZERO) {
        fps_hand_interaction_cancel(hand);
        return ENGINE_RESULT_OK;
    }
    if (is_paused || hand->phase == FPS_HAND_PHASE_IDLE) { return ENGINE_RESULT_OK; }
    FpsHingedObjectState st = {0};
    FpsHingedPose pose = {0};
    if (!resolve_target_pose(hand, hospital, &st, &pose)) {
        fps_hand_interaction_cancel(hand);
        return ENGINE_RESULT_OK;
    }
    hand->handle_world_target = pose.handle_world_position;
    hand->handle_world_rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(st.parent_yaw_deg + st.current_angle_deg), FPS_F32_ZERO);
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    if (vec3_distance(eye, hand->handle_world_target) > FPS_HAND_MAX_MAINTAIN_DIST && hand->phase != FPS_HAND_PHASE_RELEASING) {
        enter_release_phase(hand, out_audio_event);
    } else if (hand->phase == FPS_HAND_PHASE_REACHING && !target_still_focused) {
        enter_release_phase(hand, out_audio_event);
    }
    hand->phase_timer += delta_time;
    while (hand->phase != FPS_HAND_PHASE_IDLE && hand->phase_timer >= hand->phase_duration) {
        hand->phase_timer -= hand->phase_duration;
        if (hand->phase == FPS_HAND_PHASE_REACHING) {
            hand->phase = FPS_HAND_PHASE_GRASPING;
            hand->phase_duration = hand->tuning.grasp_seconds;
            hand->grasp_latched = true;
            if (out_audio_event != NULL) { *out_audio_event = hand->is_locked_probe ? FPS_AUDIO_EVENT_CROUCH : FPS_AUDIO_EVENT_EQUIP; }
        } else if (hand->phase == FPS_HAND_PHASE_GRASPING) {
            if (hand->is_locked_probe) {
                hand->phase = FPS_HAND_PHASE_LOCKED_JIGGLE;
                hand->phase_duration = hand->tuning.locked_jiggle_seconds;
                hand->locked_probe_triggered = true;
                if (out_audio_event != NULL && *out_audio_event == FPS_AUDIO_EVENT_NONE) { *out_audio_event = FPS_AUDIO_EVENT_CROUCH; }
            } else {
                hand->phase = FPS_HAND_PHASE_MOVING_LEAF;
                hand->phase_duration = hand->tuning.move_leaf_seconds;
                hand->leaf_motion_triggered = true;
                if (hand->target_kind == FPS_HAND_TARGET_DOOR && hand->target_index < FPS_HOSPITAL_DOOR_COUNT) {
                    FpsHospitalDoor *door = &hospital->doors[hand->target_index];
                    if (!door->is_open) { door->open_direction = hand->chosen_open_direction; }
                    uint32_t toggle_ev = FPS_AUDIO_EVENT_NONE;
                    engine_result_ignore(fps_hospital_toggle_door(hospital, hand->target_index, &toggle_ev));
                } else if (hand->target_kind == FPS_HAND_TARGET_PROP && hand->target_index < hospital->prop_instance_count) {
                    FpsHospitalPropInstance *prop = &hospital->prop_instances[hand->target_index];
                    float open_deg = (prop->open_angle_deg > FPS_F32_ZERO) ? prop->open_angle_deg : FPS_HINGE_DEFAULT_OPEN_DEG;
                    if (!prop->has_explicit_angle) {
                        prop->current_angle_deg = prop->is_open ? ((float)hand->chosen_open_direction * open_deg) : prop->closed_angle_deg;
                    }
                    prop->is_open = !prop->is_open;
                    prop->open_direction = hand->chosen_open_direction;
                    prop->open_angle_deg = open_deg;
                    prop->target_angle_deg = prop->is_open ? ((float)hand->chosen_open_direction * open_deg) : prop->closed_angle_deg;
                    prop->has_hinge_state = true;
                    prop->has_explicit_angle = true;
                    prop->is_moving = true;
                    prop->obstructed = false;
                }
                if (out_audio_event != NULL && *out_audio_event == FPS_AUDIO_EVENT_NONE) { *out_audio_event = FPS_AUDIO_EVENT_RELOAD; }
            }
        } else if (hand->phase == FPS_HAND_PHASE_MOVING_LEAF || hand->phase == FPS_HAND_PHASE_LOCKED_JIGGLE) {
            enter_release_phase(hand, out_audio_event);
        } else {
            fps_hand_interaction_cancel(hand);
            return ENGINE_RESULT_OK;
        }
    }
    float t = (hand->phase_duration > FPS_F32_ZERO) ? math_clamp_f32(hand->phase_timer / hand->phase_duration, FPS_F32_ZERO, FPS_F32_ONE) : FPS_F32_ONE;
    if (hand->phase == FPS_HAND_PHASE_REACHING) {
        hand->ik_weight = t;
        hand->weapon_lower_weight = t;
    } else if (hand->phase == FPS_HAND_PHASE_RELEASING) {
        hand->ik_weight = FPS_F32_ONE - t;
        hand->weapon_lower_weight = FPS_F32_ONE - t;
    } else {
        hand->ik_weight = FPS_F32_ONE;
        hand->weapon_lower_weight = FPS_F32_ONE;
    }
    solve_player_arm_ik(hand, player);
    return ENGINE_RESULT_OK;
}
