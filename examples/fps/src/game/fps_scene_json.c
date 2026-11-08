#include "game/fps_scene_json.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_scene_identity.h"
#include "game/fps_scene_entity_codec.h"
#include "scene/scene_json_reader.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"


static void update_door_in_ecs(EcsWorld *ecs, const FpsSceneComponentTypes *types, uint32_t door_idx, Vec3 pos, float yaw_deg, bool has_lock, bool locked, bool has_open, bool is_open)
{
    const EcsSparseSet *set = &ecs->sparse_sets[types->hinge_type];
    for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
        EntityId id = set->dense_entities[i];
        FpsHingeComponent *hc = (FpsHingeComponent *)ecs_world_get_mut(ecs, id, types->hinge_type);
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(ecs, id, types->transform_type);
        if (hc != NULL && tf != NULL && hc->door_index == door_idx) {
            tf->position = pos;
            tf->rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(yaw_deg), FPS_F32_ZERO);
            if (has_open) { hc->is_open = is_open; }
            hc->is_locked = (door_idx == (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE)) || (has_lock && locked);
            return;
        }
    }
}

static void clear_default_props(EcsWorld *ecs, const FpsSceneComponentTypes *types, bool only_targets)
{
    const EcsSparseSet *set = &ecs->sparse_sets[types->interactable_type];
    size_t idx = set->dense_count;
    while (idx > SIZE_ZERO) {
        idx -= SIZE_ONE;
        EntityId id = set->dense_entities[idx];
        const FpsInteractableComponent *ic = (const FpsInteractableComponent *)ecs_world_get(ecs, id, types->interactable_type);
        if (ic == NULL || ic->role == FPS_INTERACTABLE_ROLE_DOOR) { continue; }
        if (only_targets ? (ic->role == FPS_INTERACTABLE_ROLE_TRAINING_TARGET) : (ic->role != FPS_INTERACTABLE_ROLE_TRAINING_TARGET)) {
            engine_result_ignore(ecs_world_detach(ecs, id, types->interactable_type));
        }
    }
}

static float transform_yaw_degrees(const Transform3D *transform)
{
    Quat q = transform->rotation;
    float sine = FPS_F32_TWO * ((q.w * q.y) + (q.x * q.z));
    float cosine = FPS_F32_ONE - (FPS_F32_TWO * ((q.y * q.y) + (q.z * q.z)));
    return math_rad_to_deg_f32(atan2f(sine, cosine));
}

static Transform3D parse_world_transform(const char *block, size_t length, const Transform3D *parent)
{
    Transform3D local = transform3d_identity();
    local.position = scene_json_find_vec3_or(block, length, FPS_JSON_KEY_POS_X, FPS_JSON_KEY_POS_Y, FPS_JSON_KEY_POS_Z, vec3_zero());
    Vec3 rotation = scene_json_find_vec3_or(block, length, FPS_JSON_KEY_ROT_X, FPS_JSON_KEY_ROT_Y, FPS_JSON_KEY_ROT_Z, vec3_zero());
    local.rotation = quat_from_euler(math_deg_to_rad_f32(rotation.x), math_deg_to_rad_f32(rotation.y), math_deg_to_rad_f32(rotation.z));
    local.scale = scene_json_find_vec3_or(block, length, FPS_JSON_KEY_SCALE_X, FPS_JSON_KEY_SCALE_Y, FPS_JSON_KEY_SCALE_Z, vec3_one());
    return transform3d_combine(parent, &local);
}

static EngineResult parse_explicit_block(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hosp, const char *b, size_t blen, const Transform3D *world_transform, bool *cleared_props, uint32_t *next_pid)
{
    size_t own_len = blen;
    size_t rs = SIZE_ZERO, rl = SIZE_ZERO, ps = SIZE_ZERO, pl = SIZE_ZERO, as = SIZE_ZERO, al = SIZE_ZERO, ts = SIZE_ZERO, tl = SIZE_ZERO;
    bool has_role = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_ROLE, &rs, &rl);
    bool has_prof = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_PROFILE, &ps, &pl);
    bool has_asset = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_ASSET, &as, &al) || scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_MESH_PATH, &as, &al);
    uint32_t role = has_role ? fps_scene_entity_resolve_role(b + rs, rl) : FPS_INTERACTABLE_ROLE_NONE;
    if (role == FPS_INTERACTABLE_ROLE_NONE && scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_TAG, &ts, &tl) && scene_json_slice_equals((SceneJsonSlice){ b + ts, tl }, FPS_JSON_STR_TAG_TARGET)) {
        role = FPS_INTERACTABLE_ROLE_TRAINING_TARGET;
    }
    if (role == FPS_INTERACTABLE_ROLE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t prof = has_prof ? fps_scene_entity_resolve_profile(b + ps, pl) : fps_scene_entity_default_profile(role);
    if (prof == FPS_INTERACT_PROFILE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t asset = has_asset ? fps_scene_entity_resolve_asset(b + as, al) : fps_scene_entity_default_asset(role);
    if (asset == FPS_INTERACT_ASSET_NONE) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    Vec3 pos = world_transform->position;
    float yaw = transform_yaw_degrees(world_transform);
    if (role == FPS_INTERACTABLE_ROLE_DOOR) {
        uint32_t d_idx = (uint32_t)scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO);
        if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        size_t ls = SIZE_ZERO, ll = SIZE_ZERO, os = SIZE_ZERO, ol = SIZE_ZERO;
        bool has_l = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_HINGE_LOCKED, &ls, &ll);
        bool has_o = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_HINGE_OPEN, &os, &ol);
        update_door_in_ecs(ecs, types, d_idx, pos, yaw, has_l, has_l && scene_json_slice_contains((SceneJsonSlice){ b + ls, ll }, FPS_JSON_STR_TRUE), has_o, has_o && scene_json_slice_contains((SceneJsonSlice){ b + os, ol }, FPS_JSON_STR_TRUE));
        return ENGINE_RESULT_OK;
    }
    if (role != FPS_INTERACTABLE_ROLE_TRAINING_TARGET && !(*cleared_props)) {
        clear_default_props(ecs, types, false);
        *cleared_props = true;
    }
    EntityId id = {0};
    EngineResult res = ecs_world_spawn(ecs, &id);
    if (res != ENGINE_RESULT_OK) { return res; }
    Transform3D tf = *world_transform;
    size_t pers_s = SIZE_ZERO, pers_l = SIZE_ZERO, act_s = SIZE_ZERO, act_l = SIZE_ZERO;
    uint32_t room_idx = FPS_U32_ZERO;
    if (!scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_ROOM, &pers_s, &pers_l)) { engine_result_ignore(fps_hospital_get_room_by_position(hosp, pos, &room_idx)); }
    else {
        res = scene_json_parse_u32((SceneJsonSlice){ b + pers_s, pers_l }, &room_idx);
        if (res != ENGINE_RESULT_OK || room_idx >= FPS_HOSPITAL_ROOM_COUNT) { return res == ENGINE_RESULT_OK ? ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION : res; }
    }
    uint32_t sock = (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_LYING :
        ((role == FPS_INTERACTABLE_ROLE_FRIDGE) ? FPS_INTERACT_SOCKET_FRIDGE_HANDLE : FPS_INTERACT_SOCKET_NONE);
    uint32_t secondary_socket = (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT : FPS_INTERACT_SOCKET_NONE;
    size_t socket_start = SIZE_ZERO, socket_length = SIZE_ZERO;
    if (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_SOCKET, &socket_start, &socket_length)) { sock = fps_scene_entity_resolve_socket(b + socket_start, socket_length); }
    if (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_SECONDARY_SOCKET, &socket_start, &socket_length)) { secondary_socket = fps_scene_entity_resolve_socket(b + socket_start, socket_length); }
    if (sock == FPS_INTERACT_SOCKET_NONE && role != FPS_INTERACTABLE_ROLE_VENDING && role != FPS_INTERACTABLE_ROLE_TRAINING_TARGET) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    bool has_pid = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_PERSISTENT_ID, &pers_s, &pers_l) || scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_LEGACY_PERSISTENT_ID, &pers_s, &pers_l);
    uint32_t pid = *next_pid;
    if (has_pid) {
        res = scene_json_parse_u32((SceneJsonSlice){ b + pers_s, pers_l }, &pid);
        if (res != ENGINE_RESULT_OK) { return res; }
    } else {
        *next_pid += FPS_U32_ONE;
    }
    bool is_act = scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_INTERACT_ENABLED, &act_s, &act_l) ? scene_json_slice_contains((SceneJsonSlice){ b + act_s, act_l }, FPS_JSON_STR_TRUE) :
        (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_IS_ACTIVE, &act_s, &act_l) ? scene_json_slice_contains((SceneJsonSlice){ b + act_s, act_l }, FPS_JSON_STR_TRUE) : true);
    FpsInteractableComponent ic = {
        pid, role, prof, asset, sock,
        secondary_socket,
        room_idx, scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_INTERACT_REACH, FPS_INTERACT_DEFAULT_REACH),
        scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_INTERACT_BOUNDS_X, FPS_JSON_KEY_INTERACT_BOUNDS_Y, FPS_JSON_KEY_INTERACT_BOUNDS_Z, fps_scene_entity_default_bounds(role)), is_act
    };
    res = ecs_world_attach(ecs, id, types->transform_type, &tf);
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->interactable_type, &ic); }
    if (res == ENGINE_RESULT_OK && role == FPS_INTERACTABLE_ROLE_GURNEY) {
        FpsGurneyComponent gc = {
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_ENTRY_OFFSET_X, FPS_JSON_KEY_ENTRY_OFFSET_Y, FPS_JSON_KEY_ENTRY_OFFSET_Z, vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_LYING_OFFSET_X, FPS_JSON_KEY_LYING_OFFSET_Y, FPS_JSON_KEY_LYING_OFFSET_Z, vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_HEIGHT, FPS_F32_ZERO)),
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_EXIT_PRIMARY_X, FPS_JSON_KEY_EXIT_PRIMARY_Y, FPS_JSON_KEY_EXIT_PRIMARY_Z, vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_EXIT_SECONDARY_X, FPS_JSON_KEY_EXIT_SECONDARY_Y, FPS_JSON_KEY_EXIT_SECONDARY_Z, vec3_create(FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_LOOK_YAW, yaw), scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_MAX_YAW_DELTA, FPS_GURNEY_MAX_YAW_DEG),
            scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_MAX_PITCH_DELTA, FPS_GURNEY_MAX_PITCH_DEG), FPS_U32_ZERO, false
        };
        gc.lying_offset.y = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_GURNEY_LYING_Y, gc.lying_offset.y);
        gc.exit_offset_primary.x = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_GURNEY_EXIT_PRIMARY_X, gc.exit_offset_primary.x);
        gc.exit_offset_secondary.x = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_GURNEY_EXIT_SECONDARY_X, gc.exit_offset_secondary.x);
        gc.max_yaw_delta_deg = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_GURNEY_MAX_YAW, gc.max_yaw_delta_deg);
        gc.max_pitch_delta_deg = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_GURNEY_MAX_PITCH, gc.max_pitch_delta_deg);
        if (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_GURNEY_OCCUPIED, &act_s, &act_l)) { gc.is_occupied = scene_json_slice_equals((SceneJsonSlice){ b + act_s, act_l }, FPS_JSON_STR_TRUE); }
        res = ecs_world_attach(ecs, id, types->gurney_type, &gc);
    }
    if (res == ENGINE_RESULT_OK && role == FPS_INTERACTABLE_ROLE_FRIDGE) {
        FpsHingeComponent hc = {
            FPS_U32_ZERO,
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_HINGE_OFFSET_X, FPS_JSON_KEY_HINGE_OFFSET_Y, FPS_JSON_KEY_HINGE_OFFSET_Z, vec3_create(-FPS_FRIDGE_DEFAULT_DIM_X * FPS_F32_HALF, FPS_F32_ZERO, FPS_FRIDGE_DEFAULT_DIM_Z * FPS_F32_HALF)),
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_HANDLE_OFFSET_X, FPS_JSON_KEY_HANDLE_OFFSET_Y, FPS_JSON_KEY_HANDLE_OFFSET_Z, vec3_create(FPS_FRIDGE_DEFAULT_DIM_X * FPS_F32_HALF, FPS_FRIDGE_DEFAULT_DIM_Y * FPS_F32_HALF, FPS_FRIDGE_DEFAULT_DIM_Z * FPS_F32_HALF)),
            scene_json_find_vec3_or(b, own_len, FPS_JSON_KEY_LEAF_DIM_X, FPS_JSON_KEY_LEAF_DIM_Y, FPS_JSON_KEY_LEAF_DIM_Z, vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_DOOR_DEFAULT_THICK)),
            FPS_F32_ZERO, scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_HINGE_OPEN_ANGLE, FPS_HINGE_DEFAULT_OPEN_DEG), FPS_F32_ZERO,
            (int32_t)scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_OPEN_DIRECTION, (float)FPS_U32_ONE), false, false
        };
        hc.closed_angle_deg = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_HINGE_CLOSED_ANGLE, hc.closed_angle_deg);
        hc.current_angle_deg = scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_HINGE_CURRENT_ANGLE, hc.current_angle_deg);
        hc.open_direction = (int32_t)scene_json_find_f32_or(b, own_len, FPS_JSON_KEY_HINGE_DIRECTION, (float)hc.open_direction);
        if (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_HINGE_LOCKED, &act_s, &act_l)) { hc.is_locked = scene_json_slice_equals((SceneJsonSlice){ b + act_s, act_l }, FPS_JSON_STR_TRUE); }
        if (scene_json_find_value_offsets(b, own_len, FPS_JSON_KEY_HINGE_OPEN, &act_s, &act_l)) { hc.is_open = scene_json_slice_equals((SceneJsonSlice){ b + act_s, act_l }, FPS_JSON_STR_TRUE); }
        res = ecs_world_attach(ecs, id, types->hinge_type, &hc);
    }
    return res;
}

typedef struct FpsSceneLoadState {
    EcsWorld *ecs;
    const FpsSceneComponentTypes *types;
    const FpsHospital *hospital;
    bool cleared_props;
    uint32_t next_pid;
    uint32_t legacy_door_cursor;
} FpsSceneLoadState;

static EngineResult process_entity_array(FpsSceneLoadState *state, SceneJsonSlice array, const Transform3D *parent);

static EngineResult process_entity(FpsSceneLoadState *state, SceneJsonSlice object, const Transform3D *parent)
{
    size_t own_len = object.length, start = SIZE_ZERO, length = SIZE_ZERO;
    Transform3D world = parse_world_transform(object.data, own_len, parent);
    EngineResult result = ENGINE_RESULT_OK;
    if (scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_INTERACT_ROLE, &start, &length) || scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_INTERACT_PROFILE, &start, &length) || scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_INTERACT_ASSET, &start, &length)) {
        result = parse_explicit_block(state->ecs, state->types, state->hospital, object.data, object.length, &world, &state->cleared_props, &state->next_pid);
    } else if (scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_TAG, &start, &length) && scene_json_slice_equals((SceneJsonSlice){ object.data + start, length }, FPS_JSON_STR_TAG_DOOR)) {
        if (scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_MESH_PATH, &start, &length) && fps_scene_entity_resolve_asset(object.data + start, length) != FPS_INTERACT_ASSET_DOOR) { return ENGINE_RESULT_ERR_NOT_FOUND; }
        bool has_index = scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, &start, &length);
        bool quarantine = scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_NAME, &start, &length) && scene_json_slice_contains((SceneJsonSlice){ object.data + start, length }, FPS_JSON_STR_QUARANTINE);
        uint32_t door_index = has_index ? (uint32_t)scene_json_find_f32_or(object.data, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO) :
            (quarantine ? (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE) : (state->legacy_door_cursor < FPS_HOSPITAL_DOOR_COUNT ? state->legacy_door_cursor++ : FPS_U32_ZERO));
        if (door_index >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        if (has_index) { update_door_in_ecs(state->ecs, state->types, door_index, world.position, transform_yaw_degrees(&world), false, false, false, false); }
    } else if (scene_json_find_value_offsets(object.data, own_len, FPS_JSON_KEY_TAG, &start, &length) && scene_json_slice_equals((SceneJsonSlice){ object.data + start, length }, FPS_JSON_STR_TAG_TARGET)) {
        result = parse_explicit_block(state->ecs, state->types, state->hospital, object.data, object.length, &world, &state->cleared_props, &state->next_pid);
    }
    SceneJsonSlice children = {0};
    if (result == ENGINE_RESULT_OK && scene_json_find_array(object, FPS_JSON_KEY_CHILDREN, &children)) { result = process_entity_array(state, children, &world); }
    return result;
}

static EngineResult process_entity_array(FpsSceneLoadState *state, SceneJsonSlice array, const Transform3D *parent)
{
    size_t cursor = SIZE_ZERO;
    SceneJsonSlice object = {0};
    EngineResult result = scene_json_next_object(array, &cursor, &object);
    while (result == ENGINE_RESULT_OK) {
        EngineResult entity_result = process_entity(state, object, parent);
        if (entity_result != ENGINE_RESULT_OK) { return entity_result; }
        result = scene_json_next_object(array, &cursor, &object);
    }
    return result == ENGINE_RESULT_ERR_NOT_FOUND ? ENGINE_RESULT_OK : result;
}

static EngineResult load_into_world(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hospital, const char *json_text, size_t text_length)
{
    if (ecs->sparse_sets[types->interactable_type].dense_count == SIZE_ZERO) {
        EngineResult pop = fps_scene_bindings_populate_defaults(ecs, types, hospital);
        if (pop != ENGINE_RESULT_OK) { return pop; }
    }
    clear_default_props(ecs, types, true);
    SceneJsonSlice root = { json_text, text_length }, entities = {0};
    if (!scene_json_find_array(root, FPS_SCENE_IDENTITY_KEY_ENTITIES, &entities)) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    FpsSceneLoadState state = { ecs, types, hospital, false, FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY, FPS_U32_ZERO };
    Transform3D root_transform = transform3d_identity();
    return process_entity_array(&state, entities, &root_transform);
}

EngineResult fps_scene_bindings_load_json(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *default_hospital, const char *json_text, size_t text_length)
{
    if (ecs == NULL || types == NULL || !types->is_registered || default_hospital == NULL || json_text == NULL || text_length == SIZE_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult result = fps_scene_identity_validate(json_text, text_length);
    if (result != ENGINE_RESULT_OK) { return result; }
    EcsWorld preflight = {0};
    result = ecs_world_init(&preflight, ecs->allocator, ecs_entity_pool_capacity(&ecs->entity_pool));
    FpsSceneComponentTypes preflight_types = {0};
    if (result == ENGINE_RESULT_OK) { result = fps_scene_bindings_register(&preflight, NULL, &preflight_types); }
    if (result == ENGINE_RESULT_OK) { result = load_into_world(&preflight, &preflight_types, default_hospital, json_text, text_length); }
    ecs_world_cleanup(&preflight);
    if (result != ENGINE_RESULT_OK) { return result; }
    return load_into_world(ecs, types, default_hospital, json_text, text_length);
}
