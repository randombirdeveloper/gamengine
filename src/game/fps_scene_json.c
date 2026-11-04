#include "game/fps_scene_json.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_scene_json_scanner.h"
#include "game/fps_scene_identity.h"
#include "scene/scene_json_reader.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"

static uint32_t resolve_role(const char *s, size_t l)
{
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_ROLE_DOOR)) { return FPS_INTERACTABLE_ROLE_DOOR; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_ROLE_FRIDGE)) { return FPS_INTERACTABLE_ROLE_FRIDGE; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_ROLE_GURNEY)) { return FPS_INTERACTABLE_ROLE_GURNEY; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_ROLE_VENDING)) { return FPS_INTERACTABLE_ROLE_VENDING; }
    return fps_scene_json_slice_equals(s, l, FPS_JSON_STR_ROLE_TARGET) ? FPS_INTERACTABLE_ROLE_TRAINING_TARGET : FPS_INTERACTABLE_ROLE_NONE;
}

static uint32_t resolve_profile(const char *s, size_t l)
{
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_DOOR)) { return FPS_INTERACT_PROFILE_HOSPITAL_DOOR; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_QUARANTINE)) { return FPS_INTERACT_PROFILE_QUARANTINE_DOOR; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_FRIDGE)) { return FPS_INTERACT_PROFILE_MEDICAL_FRIDGE; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_GURNEY)) { return FPS_INTERACT_PROFILE_HOSPITAL_GURNEY; }
    if (fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_VENDING)) { return FPS_INTERACT_PROFILE_VENDING_MACHINE; }
    return fps_scene_json_slice_equals(s, l, FPS_JSON_STR_PROF_TARGET) ? FPS_INTERACT_PROFILE_TRAINING_TARGET : FPS_INTERACT_PROFILE_NONE;
}

static uint32_t resolve_asset(const char *s, size_t l)
{
    if (fps_scene_json_slice_contains(s, l, FPS_JSON_STR_ASSET_DOOR)) { return FPS_INTERACT_ASSET_DOOR; }
    if (fps_scene_json_slice_contains(s, l, FPS_JSON_STR_ASSET_GURNEY)) { return FPS_INTERACT_ASSET_GURNEY; }
    if (fps_scene_json_slice_contains(s, l, FPS_JSON_STR_ASSET_VENDING)) { return FPS_INTERACT_ASSET_VENDING; }
    if (fps_scene_json_slice_contains(s, l, FPS_JSON_STR_ASSET_FRIDGE)) { return FPS_INTERACT_ASSET_FRIDGE; }
    return fps_scene_json_slice_contains(s, l, FPS_JSON_STR_ASSET_TARGET) ? FPS_INTERACT_ASSET_TARGET : FPS_INTERACT_ASSET_NONE;
}

static uint32_t default_prof(uint32_t role)
{
    static const uint32_t LUT[] = {
        FPS_INTERACT_PROFILE_NONE, FPS_INTERACT_PROFILE_HOSPITAL_DOOR,
        FPS_INTERACT_PROFILE_MEDICAL_FRIDGE, FPS_INTERACT_PROFILE_HOSPITAL_GURNEY,
        FPS_INTERACT_PROFILE_VENDING_MACHINE, FPS_INTERACT_PROFILE_TRAINING_TARGET
    };
    return (role < sizeof(LUT) / sizeof(LUT[INDEX_FIRST])) ? LUT[role] : FPS_INTERACT_PROFILE_NONE;
}

static uint32_t default_asset(uint32_t role)
{
    static const uint32_t LUT[] = {
        FPS_INTERACT_ASSET_NONE, FPS_INTERACT_ASSET_DOOR,
        FPS_INTERACT_ASSET_FRIDGE, FPS_INTERACT_ASSET_GURNEY,
        FPS_INTERACT_ASSET_VENDING, FPS_INTERACT_ASSET_TARGET
    };
    return (role < sizeof(LUT) / sizeof(LUT[INDEX_FIRST])) ? LUT[role] : FPS_INTERACT_ASSET_NONE;
}

static Vec3 default_dims(uint32_t role)
{
    if (role == FPS_INTERACTABLE_ROLE_GURNEY) { return vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z); }
    if (role == FPS_INTERACTABLE_ROLE_FRIDGE) { return vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_FRIDGE_DEFAULT_DIM_Z); }
    if (role == FPS_INTERACTABLE_ROLE_TRAINING_TARGET) { return vec3_create(FPS_F32_ONE, FPS_F32_TWO, FPS_F32_ONE); }
    return vec3_create(FPS_VENDING_DEFAULT_DIM_X, FPS_VENDING_DEFAULT_DIM_Y, FPS_VENDING_DEFAULT_DIM_Z);
}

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

static void clear_default_props(EcsWorld *ecs, const FpsSceneComponentTypes *types)
{
    const EcsSparseSet *set = &ecs->sparse_sets[types->interactable_type];
    size_t idx = set->dense_count;
    while (idx > SIZE_ZERO) {
        idx -= SIZE_ONE;
        EntityId id = set->dense_entities[idx];
        const FpsInteractableComponent *ic = (const FpsInteractableComponent *)ecs_world_get(ecs, id, types->interactable_type);
        if (ic != NULL && ic->role != FPS_INTERACTABLE_ROLE_DOOR) {
            engine_result_ignore(ecs_world_detach(ecs, id, types->interactable_type));
        }
    }
}

static EngineResult parse_explicit_block(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hosp, const char *b, size_t blen, bool *cleared_props, uint32_t *next_pid)
{
    size_t own_len = fps_scene_json_entity_own_len(b, blen);
    size_t rs = SIZE_ZERO, rl = SIZE_ZERO, ps = SIZE_ZERO, pl = SIZE_ZERO, as = SIZE_ZERO, al = SIZE_ZERO, ts = SIZE_ZERO, tl = SIZE_ZERO;
    bool has_role = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_ROLE, &rs, &rl);
    bool has_prof = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_PROFILE, &ps, &pl);
    bool has_asset = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_ASSET, &as, &al) || fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_MESH_PATH, &as, &al);
    uint32_t role = has_role ? resolve_role(b + rs, rl) : FPS_INTERACTABLE_ROLE_NONE;
    if (role == FPS_INTERACTABLE_ROLE_NONE && fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_TAG, &ts, &tl) && fps_scene_json_slice_equals(b + ts, tl, FPS_JSON_STR_TAG_TARGET)) {
        role = FPS_INTERACTABLE_ROLE_TRAINING_TARGET;
    }
    if (role == FPS_INTERACTABLE_ROLE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t prof = has_prof ? resolve_profile(b + ps, pl) : default_prof(role);
    if (prof == FPS_INTERACT_PROFILE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t asset = has_asset ? resolve_asset(b + as, al) : default_asset(role);
    if (asset == FPS_INTERACT_ASSET_NONE) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    Vec3 pos = fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_POS_X, FPS_JSON_KEY_POS_Y, FPS_JSON_KEY_POS_Z, vec3_zero());
    float yaw = fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_ROT_Y, FPS_F32_ZERO);
    if (role == FPS_INTERACTABLE_ROLE_DOOR) {
        uint32_t d_idx = (uint32_t)fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO);
        if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        size_t ls = SIZE_ZERO, ll = SIZE_ZERO, os = SIZE_ZERO, ol = SIZE_ZERO;
        bool has_l = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_HINGE_LOCKED, &ls, &ll);
        bool has_o = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_HINGE_OPEN, &os, &ol);
        update_door_in_ecs(ecs, types, d_idx, pos, yaw, has_l, has_l && fps_scene_json_slice_contains(b + ls, ll, FPS_JSON_STR_TRUE), has_o, has_o && fps_scene_json_slice_contains(b + os, ol, FPS_JSON_STR_TRUE));
        return ENGINE_RESULT_OK;
    }
    if (!(*cleared_props)) {
        clear_default_props(ecs, types);
        *cleared_props = true;
    }
    EntityId id = {0};
    EngineResult res = ecs_world_spawn(ecs, &id);
    if (res != ENGINE_RESULT_OK) { return res; }
    Transform3D tf = transform3d_identity();
    tf.position = pos;
    tf.rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(yaw), FPS_F32_ZERO);
    tf.scale = fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_SCALE_X, FPS_JSON_KEY_SCALE_Y, FPS_JSON_KEY_SCALE_Z, vec3_one());
    uint32_t room_idx = FPS_U32_ZERO;
    engine_result_ignore(fps_hospital_get_room_by_position(hosp, pos, &room_idx));
    uint32_t sock = (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_LYING :
        ((role == FPS_INTERACTABLE_ROLE_FRIDGE) ? FPS_INTERACT_SOCKET_FRIDGE_HANDLE : FPS_INTERACT_SOCKET_NONE);
    size_t pers_s = SIZE_ZERO, pers_l = SIZE_ZERO, act_s = SIZE_ZERO, act_l = SIZE_ZERO;
    bool has_pid = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_PERSISTENT_ID, &pers_s, &pers_l);
    uint32_t pid = *next_pid;
    if (has_pid) {
        res = scene_json_parse_u32((SceneJsonSlice){ b + pers_s, pers_l }, &pid);
        if (res != ENGINE_RESULT_OK) { return res; }
    } else {
        *next_pid += FPS_U32_ONE;
    }
    bool is_act = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_IS_ACTIVE, &act_s, &act_l) ? fps_scene_json_slice_contains(b + act_s, act_l, FPS_JSON_STR_TRUE) : true;
    FpsInteractableComponent ic = {
        pid, role, prof, asset, sock,
        (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT : FPS_INTERACT_SOCKET_NONE,
        room_idx, fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_INTERACT_REACH, FPS_INTERACT_DEFAULT_REACH), default_dims(role), is_act
    };
    res = ecs_world_attach(ecs, id, types->transform_type, &tf);
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->interactable_type, &ic); }
    if (res == ENGINE_RESULT_OK && role == FPS_INTERACTABLE_ROLE_GURNEY) {
        FpsGurneyComponent gc = {
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_ENTRY_OFFSET_X, FPS_JSON_KEY_ENTRY_OFFSET_Y, FPS_JSON_KEY_ENTRY_OFFSET_Z, vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_LYING_OFFSET_X, FPS_JSON_KEY_LYING_OFFSET_Y, FPS_JSON_KEY_LYING_OFFSET_Z, vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_HEIGHT, FPS_F32_ZERO)),
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_EXIT_PRIMARY_X, FPS_JSON_KEY_EXIT_PRIMARY_Y, FPS_JSON_KEY_EXIT_PRIMARY_Z, vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_EXIT_SECONDARY_X, FPS_JSON_KEY_EXIT_SECONDARY_Y, FPS_JSON_KEY_EXIT_SECONDARY_Z, vec3_create(FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO)),
            fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_LOOK_YAW, yaw), fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_MAX_YAW_DELTA, FPS_GURNEY_MAX_YAW_DEG),
            fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_MAX_PITCH_DELTA, FPS_GURNEY_MAX_PITCH_DEG), FPS_U32_ZERO, false
        };
        res = ecs_world_attach(ecs, id, types->gurney_type, &gc);
    }
    if (res == ENGINE_RESULT_OK && role == FPS_INTERACTABLE_ROLE_FRIDGE) {
        FpsHingeComponent hc = {
            FPS_U32_ZERO,
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_HINGE_OFFSET_X, FPS_JSON_KEY_HINGE_OFFSET_Y, FPS_JSON_KEY_HINGE_OFFSET_Z, vec3_create(-FPS_FRIDGE_DEFAULT_DIM_X * FPS_F32_HALF, FPS_F32_ZERO, FPS_FRIDGE_DEFAULT_DIM_Z * FPS_F32_HALF)),
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_HANDLE_OFFSET_X, FPS_JSON_KEY_HANDLE_OFFSET_Y, FPS_JSON_KEY_HANDLE_OFFSET_Z, vec3_create(FPS_FRIDGE_DEFAULT_DIM_X * FPS_F32_HALF, FPS_FRIDGE_DEFAULT_DIM_Y * FPS_F32_HALF, FPS_FRIDGE_DEFAULT_DIM_Z * FPS_F32_HALF)),
            fps_scene_json_find_v3(b, own_len, FPS_JSON_KEY_LEAF_DIM_X, FPS_JSON_KEY_LEAF_DIM_Y, FPS_JSON_KEY_LEAF_DIM_Z, vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_DOOR_DEFAULT_THICK)),
            FPS_F32_ZERO, fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_HINGE_OPEN_ANGLE, FPS_HINGE_DEFAULT_OPEN_DEG), FPS_F32_ZERO,
            (int32_t)fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_OPEN_DIRECTION, (float)FPS_U32_ONE), false, false
        };
        res = ecs_world_attach(ecs, id, types->hinge_type, &hc);
    }
    return res;
}

EngineResult fps_scene_bindings_load_json(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *default_hospital, const char *json_text, size_t text_length)
{
    if (ecs == NULL || types == NULL || !types->is_registered || default_hospital == NULL || json_text == NULL || text_length == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult identity_result = fps_scene_identity_validate(json_text, text_length);
    if (identity_result != ENGINE_RESULT_OK) { return identity_result; }
    if (ecs->sparse_sets[types->interactable_type].dense_count == SIZE_ZERO) {
        EngineResult pop = fps_scene_bindings_populate_defaults(ecs, types, default_hospital);
        if (pop != ENGINE_RESULT_OK) { return pop; }
    }
    uint32_t seen_ids[FPS_JSON_MAX_ENTITIES];
    size_t seen_count = SIZE_ZERO;
    bool cleared_props = false;
    uint32_t next_pid = FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY;
    uint32_t legacy_door_cursor = FPS_U32_ZERO;
    size_t idx = SIZE_ZERO;
    while (idx < text_length && json_text[idx] != FPS_JSON_CHAR_BRACKET_OPEN) { idx += SIZE_ONE; }
    for (idx += SIZE_ONE; idx < text_length && json_text[idx] != FPS_JSON_CHAR_BRACKET_CLOSE; idx += SIZE_ONE) {
        if (json_text[idx] != FPS_JSON_CHAR_BRACE_OPEN) { continue; }
        size_t bstart = idx, depth = SIZE_ONE;
        for (idx += SIZE_ONE; idx < text_length && depth > SIZE_ZERO; idx += SIZE_ONE) {
            if (json_text[idx] == FPS_JSON_CHAR_BRACE_OPEN) { depth += SIZE_ONE; }
            else if (json_text[idx] == FPS_JSON_CHAR_BRACE_CLOSE) { depth -= SIZE_ONE; }
        }
        if (depth != SIZE_ZERO) { break; }
        const char *b = json_text + bstart;
        size_t blen = idx - bstart, s = SIZE_ZERO, l = SIZE_ZERO;
        idx -= SIZE_ONE;
        size_t own_len = fps_scene_json_entity_own_len(b, blen);
        size_t id_s = SIZE_ZERO, id_l = SIZE_ZERO;
        if (fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_ID, &id_s, &id_l)) {
            uint32_t ent_id = FPS_U32_ZERO;
            EngineResult id_result = scene_json_parse_u32((SceneJsonSlice){ b + id_s, id_l }, &ent_id);
            if (id_result != ENGINE_RESULT_OK) { return id_result; }
            for (size_t k = SIZE_ZERO; k < seen_count; k += SIZE_ONE) {
                if (seen_ids[k] == ent_id) { return ENGINE_RESULT_ERR_ALREADY_EXISTS; }
            }
            if (seen_count < FPS_JSON_MAX_ENTITIES) { seen_ids[seen_count++] = ent_id; }
        }
        if (fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_ROLE, &s, &l) || fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_PROFILE, &s, &l) || fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_INTERACT_ASSET, &s, &l)) {
            EngineResult res = parse_explicit_block(ecs, types, default_hospital, b, blen, &cleared_props, &next_pid);
            if (res != ENGINE_RESULT_OK) { return res; }
        } else if (fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_TAG, &s, &l) && fps_scene_json_slice_equals(b + s, l, FPS_JSON_STR_TAG_DOOR)) {
            if (fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_MESH_PATH, &s, &l) && resolve_asset(b + s, l) != FPS_INTERACT_ASSET_DOOR) {
                return ENGINE_RESULT_ERR_NOT_FOUND;
            }
            bool has_door_idx = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, &s, &l);
            bool is_quarantine = fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_NAME, &s, &l) && fps_scene_json_slice_contains(b + s, l, FPS_JSON_STR_QUARANTINE);
            uint32_t d_idx = has_door_idx ? (uint32_t)fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO) :
                (is_quarantine ? (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE) : (legacy_door_cursor < FPS_HOSPITAL_DOOR_COUNT ? legacy_door_cursor++ : FPS_U32_ZERO));
            if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
            if (has_door_idx) {
                Vec3 pos = vec3_create(fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_POS_X, default_hospital->doors[d_idx].position.x), fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_POS_Y, FPS_F32_ZERO), fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_POS_Z, default_hospital->doors[d_idx].position.z));
                update_door_in_ecs(ecs, types, d_idx, pos, fps_scene_json_find_f32(b, own_len, FPS_JSON_KEY_ROT_Y, FPS_F32_ZERO), false, false, false, false);
            }
        } else if (fps_scene_json_find_key(b, own_len, FPS_JSON_KEY_TAG, &s, &l) && fps_scene_json_slice_equals(b + s, l, FPS_JSON_STR_TAG_TARGET)) {
            EngineResult res = parse_explicit_block(ecs, types, default_hospital, b, blen, &cleared_props, &next_pid);
            if (res != ENGINE_RESULT_OK) { return res; }
        }
    }
    return ENGINE_RESULT_OK;
}
