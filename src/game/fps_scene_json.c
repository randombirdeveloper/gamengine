#include "game/fps_scene_json.h"
#include <string.h>
#include "core/core_defs.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"

static bool slice_contains(const char *s, size_t slen, const char *needle)
{
    if (s == NULL || needle == NULL) { return false; }
    size_t nlen = strlen(needle);
    if (nlen == SIZE_ZERO || slen < nlen) { return false; }
    for (size_t i = SIZE_ZERO; i + nlen <= slen; i += SIZE_ONE) {
        if (strncmp(s + i, needle, nlen) == I32_ZERO) { return true; }
    }
    return false;
}

static bool slice_equals(const char *s, size_t slen, const char *target)
{
    if (s == NULL || target == NULL) { return false; }
    size_t tlen = strlen(target);
    return (slen == tlen) && (strncmp(s, target, tlen) == I32_ZERO);
}

static float parse_float(const char *str, size_t len)
{
    if (str == NULL || len == SIZE_ZERO) { return FPS_F32_ZERO; }
    bool neg = (str[INDEX_FIRST] == FPS_JSON_CHAR_MINUS);
    size_t idx = neg ? SIZE_ONE : SIZE_ZERO;
    float val = FPS_F32_ZERO;
    while (idx < len && str[idx] >= FPS_JSON_CHAR_ZERO && str[idx] <= FPS_JSON_CHAR_NINE) {
        val = (val * FPS_JSON_DECIMAL_BASE) + (float)(str[idx] - FPS_JSON_CHAR_ZERO);
        idx += SIZE_ONE;
    }
    if (idx < len && str[idx] == FPS_JSON_CHAR_DOT) {
        idx += SIZE_ONE;
        float div = FPS_JSON_DECIMAL_BASE;
        while (idx < len && str[idx] >= FPS_JSON_CHAR_ZERO && str[idx] <= FPS_JSON_CHAR_NINE) {
            val += (float)(str[idx] - FPS_JSON_CHAR_ZERO) / div;
            div *= FPS_JSON_DECIMAL_BASE;
            idx += SIZE_ONE;
        }
    }
    return neg ? -val : val;
}

static bool find_key(const char *b, size_t blen, const char *key, size_t *out_s, size_t *out_l)
{
    size_t klen = strlen(key);
    for (size_t i = SIZE_ZERO; i + klen + FPS_U32_THREE < blen; i += SIZE_ONE) {
        if (b[i] != FPS_JSON_CHAR_QUOTE || strncmp(b + i + SIZE_ONE, key, klen) != I32_ZERO || b[i + SIZE_ONE + klen] != FPS_JSON_CHAR_QUOTE) { continue; }
        size_t p = i + SIZE_ONE + klen + SIZE_ONE;
        while (p < blen && (b[p] == FPS_JSON_CHAR_SPACE || b[p] == FPS_JSON_CHAR_COLON)) { p += SIZE_ONE; }
        if (p >= blen) { return false; }
        if (b[p] == FPS_JSON_CHAR_QUOTE) {
            p += SIZE_ONE;
            *out_s = p;
            while (p < blen && b[p] != FPS_JSON_CHAR_QUOTE) { p += SIZE_ONE; }
            *out_l = p - *out_s;
            return (*out_l > SIZE_ZERO);
        }
        *out_s = p;
        while (p < blen && b[p] != FPS_JSON_CHAR_COMMA && b[p] != FPS_JSON_CHAR_BRACE_CLOSE && b[p] != FPS_JSON_CHAR_SPACE) { p += SIZE_ONE; }
        if ((p - *out_s) == FPS_JSON_NULL_LEN && strncmp(b + *out_s, FPS_JSON_STR_NULL, FPS_JSON_NULL_LEN) == I32_ZERO) { return false; }
        *out_l = p - *out_s;
        return (*out_l > SIZE_ZERO);
    }
    return false;
}

static float find_f32(const char *b, size_t blen, const char *key, float fallback)
{
    size_t s = SIZE_ZERO, l = SIZE_ZERO;
    return find_key(b, blen, key, &s, &l) ? parse_float(b + s, l) : fallback;
}

static uint32_t resolve_role(const char *s, size_t l)
{
    if (slice_equals(s, l, FPS_JSON_STR_ROLE_DOOR)) { return FPS_INTERACTABLE_ROLE_DOOR; }
    if (slice_equals(s, l, FPS_JSON_STR_ROLE_FRIDGE)) { return FPS_INTERACTABLE_ROLE_FRIDGE; }
    if (slice_equals(s, l, FPS_JSON_STR_ROLE_GURNEY)) { return FPS_INTERACTABLE_ROLE_GURNEY; }
    if (slice_equals(s, l, FPS_JSON_STR_ROLE_VENDING)) { return FPS_INTERACTABLE_ROLE_VENDING; }
    if (slice_equals(s, l, FPS_JSON_STR_ROLE_TARGET)) { return FPS_INTERACTABLE_ROLE_TRAINING_TARGET; }
    return FPS_INTERACTABLE_ROLE_NONE;
}

static uint32_t resolve_profile(const char *s, size_t l)
{
    if (slice_equals(s, l, FPS_JSON_STR_PROF_DOOR)) { return FPS_INTERACT_PROFILE_HOSPITAL_DOOR; }
    if (slice_equals(s, l, FPS_JSON_STR_PROF_QUARANTINE)) { return FPS_INTERACT_PROFILE_QUARANTINE_DOOR; }
    if (slice_equals(s, l, FPS_JSON_STR_PROF_FRIDGE)) { return FPS_INTERACT_PROFILE_MEDICAL_FRIDGE; }
    if (slice_equals(s, l, FPS_JSON_STR_PROF_GURNEY)) { return FPS_INTERACT_PROFILE_HOSPITAL_GURNEY; }
    if (slice_equals(s, l, FPS_JSON_STR_PROF_VENDING)) { return FPS_INTERACT_PROFILE_VENDING_MACHINE; }
    if (slice_equals(s, l, FPS_JSON_STR_PROF_TARGET)) { return FPS_INTERACT_PROFILE_TRAINING_TARGET; }
    return FPS_INTERACT_PROFILE_NONE;
}

static uint32_t resolve_asset(const char *s, size_t l)
{
    if (slice_contains(s, l, FPS_JSON_STR_ASSET_DOOR)) { return FPS_INTERACT_ASSET_DOOR; }
    if (slice_contains(s, l, FPS_JSON_STR_ASSET_GURNEY)) { return FPS_INTERACT_ASSET_GURNEY; }
    if (slice_contains(s, l, FPS_JSON_STR_ASSET_VENDING)) { return FPS_INTERACT_ASSET_VENDING; }
    if (slice_contains(s, l, FPS_JSON_STR_ASSET_FRIDGE)) { return FPS_INTERACT_ASSET_FRIDGE; }
    if (slice_contains(s, l, FPS_JSON_STR_ASSET_TARGET)) { return FPS_INTERACT_ASSET_TARGET; }
    return FPS_INTERACT_ASSET_NONE;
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
            if (has_lock) { hc->is_locked = locked; }
            if (door_idx == (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE)) { hc->is_locked = true; }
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
    size_t rs = SIZE_ZERO, rl = SIZE_ZERO, ps = SIZE_ZERO, pl = SIZE_ZERO, as = SIZE_ZERO, al = SIZE_ZERO;
    bool has_role = find_key(b, blen, FPS_JSON_KEY_INTERACT_ROLE, &rs, &rl);
    bool has_prof = find_key(b, blen, FPS_JSON_KEY_INTERACT_PROFILE, &ps, &pl);
    bool has_asset = find_key(b, blen, FPS_JSON_KEY_INTERACT_ASSET, &as, &al) || find_key(b, blen, FPS_JSON_KEY_MESH_PATH, &as, &al);
    uint32_t role = has_role ? resolve_role(b + rs, rl) : FPS_INTERACTABLE_ROLE_NONE;
    if (role == FPS_INTERACTABLE_ROLE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t prof = has_prof ? resolve_profile(b + ps, pl) :
        (role == FPS_INTERACTABLE_ROLE_DOOR ? FPS_INTERACT_PROFILE_HOSPITAL_DOOR :
        (role == FPS_INTERACTABLE_ROLE_FRIDGE ? FPS_INTERACT_PROFILE_MEDICAL_FRIDGE :
        (role == FPS_INTERACTABLE_ROLE_GURNEY ? FPS_INTERACT_PROFILE_HOSPITAL_GURNEY : FPS_INTERACT_PROFILE_VENDING_MACHINE)));
    if (prof == FPS_INTERACT_PROFILE_NONE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t asset = has_asset ? resolve_asset(b + as, al) :
        (role == FPS_INTERACTABLE_ROLE_DOOR ? FPS_INTERACT_ASSET_DOOR :
        (role == FPS_INTERACTABLE_ROLE_FRIDGE ? FPS_INTERACT_ASSET_FRIDGE :
        (role == FPS_INTERACTABLE_ROLE_GURNEY ? FPS_INTERACT_ASSET_GURNEY : FPS_INTERACT_ASSET_VENDING)));
    if (asset == FPS_INTERACT_ASSET_NONE) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    Vec3 pos = vec3_create(find_f32(b, blen, FPS_JSON_KEY_POS_X, FPS_F32_ZERO), find_f32(b, blen, FPS_JSON_KEY_POS_Y, FPS_F32_ZERO), find_f32(b, blen, FPS_JSON_KEY_POS_Z, FPS_F32_ZERO));
    float yaw = find_f32(b, blen, FPS_JSON_KEY_ROT_Y, FPS_F32_ZERO);
    if (role == FPS_INTERACTABLE_ROLE_DOOR) {
        uint32_t d_idx = (uint32_t)find_f32(b, blen, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO);
        if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        size_t ls = SIZE_ZERO, ll = SIZE_ZERO, os = SIZE_ZERO, ol = SIZE_ZERO;
        bool has_l = find_key(b, blen, FPS_JSON_KEY_HINGE_LOCKED, &ls, &ll);
        bool has_o = find_key(b, blen, FPS_JSON_KEY_HINGE_OPEN, &os, &ol);
        update_door_in_ecs(ecs, types, d_idx, pos, yaw, has_l, has_l && slice_contains(b + ls, ll, FPS_JSON_STR_TRUE), has_o, has_o && slice_contains(b + os, ol, FPS_JSON_STR_TRUE));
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
    tf.scale = vec3_create(find_f32(b, blen, FPS_JSON_KEY_SCALE_X, FPS_F32_ONE), find_f32(b, blen, FPS_JSON_KEY_SCALE_Y, FPS_F32_ONE), find_f32(b, blen, FPS_JSON_KEY_SCALE_Z, FPS_F32_ONE));
    uint32_t room_idx = FPS_U32_ZERO;
    engine_result_ignore(fps_hospital_get_room_by_position(hosp, pos, &room_idx));
    Vec3 dims = (role == FPS_INTERACTABLE_ROLE_GURNEY) ? vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z) :
        ((role == FPS_INTERACTABLE_ROLE_FRIDGE) ? vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_FRIDGE_DEFAULT_DIM_Z) :
                                                  vec3_create(FPS_VENDING_DEFAULT_DIM_X, FPS_VENDING_DEFAULT_DIM_Y, FPS_VENDING_DEFAULT_DIM_Z));
    uint32_t sock = (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_LYING :
        ((role == FPS_INTERACTABLE_ROLE_FRIDGE) ? FPS_INTERACT_SOCKET_FRIDGE_HANDLE : FPS_INTERACT_SOCKET_NONE);
    FpsInteractableComponent ic = {
        (*next_pid)++, role, prof, asset, sock,
        (role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT : FPS_INTERACT_SOCKET_NONE,
        room_idx, find_f32(b, blen, FPS_JSON_KEY_INTERACT_REACH, FPS_INTERACT_DEFAULT_REACH), dims, true
    };
    res = ecs_world_attach(ecs, id, types->transform_type, &tf);
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->interactable_type, &ic); }
    return res;
}

EngineResult fps_scene_bindings_load_json(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *default_hospital, const char *json_text, size_t text_length)
{
    if (ecs == NULL || types == NULL || !types->is_registered || default_hospital == NULL || json_text == NULL || text_length == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ecs->sparse_sets[types->interactable_type].dense_count == SIZE_ZERO) {
        EngineResult pop = fps_scene_bindings_populate_defaults(ecs, types, default_hospital);
        if (pop != ENGINE_RESULT_OK) { return pop; }
    }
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
        if (find_key(b, blen, FPS_JSON_KEY_INTERACT_ROLE, &s, &l) || find_key(b, blen, FPS_JSON_KEY_INTERACT_PROFILE, &s, &l) || find_key(b, blen, FPS_JSON_KEY_INTERACT_ASSET, &s, &l)) {
            EngineResult res = parse_explicit_block(ecs, types, default_hospital, b, blen, &cleared_props, &next_pid);
            if (res != ENGINE_RESULT_OK) { return res; }
        } else if (find_key(b, blen, FPS_JSON_KEY_TAG, &s, &l) && slice_equals(b + s, l, FPS_JSON_STR_TAG_DOOR)) {
            if (find_key(b, blen, FPS_JSON_KEY_MESH_PATH, &s, &l) && resolve_asset(b + s, l) != FPS_INTERACT_ASSET_DOOR) {
                return ENGINE_RESULT_ERR_NOT_FOUND;
            }
            bool has_door_idx = find_key(b, blen, FPS_JSON_KEY_HINGE_DOOR_INDEX, &s, &l);
            bool is_quarantine = find_key(b, blen, FPS_JSON_KEY_NAME, &s, &l) && slice_contains(b + s, l, FPS_JSON_STR_QUARANTINE);
            uint32_t d_idx = has_door_idx ? (uint32_t)find_f32(b, blen, FPS_JSON_KEY_HINGE_DOOR_INDEX, FPS_F32_ZERO) :
                (is_quarantine ? (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE) : (legacy_door_cursor < FPS_HOSPITAL_DOOR_COUNT ? legacy_door_cursor++ : FPS_U32_ZERO));
            if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
            if (has_door_idx) {
                Vec3 pos = vec3_create(find_f32(b, blen, FPS_JSON_KEY_POS_X, default_hospital->doors[d_idx].position.x), find_f32(b, blen, FPS_JSON_KEY_POS_Y, FPS_F32_ZERO), find_f32(b, blen, FPS_JSON_KEY_POS_Z, default_hospital->doors[d_idx].position.z));
                update_door_in_ecs(ecs, types, d_idx, pos, find_f32(b, blen, FPS_JSON_KEY_ROT_Y, FPS_F32_ZERO), false, false, false, false);
            }
        }
    }
    return ENGINE_RESULT_OK;
}
