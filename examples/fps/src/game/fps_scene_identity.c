#include "game/fps_scene_identity.h"
#include "core/core_defs.h"
#include "scene/scene_json_reader.h"

typedef struct FpsSceneIdentityState {
    uint32_t entity_ids[FPS_JSON_MAX_ENTITIES];
    uint32_t persistent_ids[FPS_JSON_MAX_ENTITIES];
    size_t entity_count;
    size_t persistent_count;
} FpsSceneIdentityState;

static EngineResult add_unique(uint32_t value, uint32_t *values, size_t *count)
{
    for (size_t index = SIZE_ZERO; index < *count; index += SIZE_ONE) {
        if (values[index] == value) { return ENGINE_RESULT_ERR_ALREADY_EXISTS; }
    }
    if (*count >= FPS_JSON_MAX_ENTITIES) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    values[*count] = value;
    *count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult validate_optional_id(SceneJsonSlice object, const char *key, uint32_t *values, size_t *count)
{
    SceneJsonSlice value = {0};
    if (!scene_json_find_value(object, key, &value)) { return ENGINE_RESULT_OK; }
    uint32_t parsed = FPS_U32_ZERO;
    EngineResult result = scene_json_parse_u32(value, &parsed);
    return result == ENGINE_RESULT_OK ? add_unique(parsed, values, count) : result;
}

static EngineResult validate_array(SceneJsonSlice array, uint32_t depth, FpsSceneIdentityState *state);

static EngineResult validate_object(SceneJsonSlice object, uint32_t depth, FpsSceneIdentityState *state)
{
    if (depth > FPS_SCENE_IDENTITY_MAX_DEPTH) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    EngineResult result = validate_optional_id(object, FPS_JSON_KEY_ID, state->entity_ids, &state->entity_count);
    if (result == ENGINE_RESULT_OK) {
        SceneJsonSlice current = {0}, legacy = {0};
        bool has_current = scene_json_find_value(object, FPS_JSON_KEY_PERSISTENT_ID, &current);
        bool has_legacy = scene_json_find_value(object, FPS_JSON_KEY_LEGACY_PERSISTENT_ID, &legacy);
        if (has_current && has_legacy) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        result = validate_optional_id(object, has_current ? FPS_JSON_KEY_PERSISTENT_ID : FPS_JSON_KEY_LEGACY_PERSISTENT_ID, state->persistent_ids, &state->persistent_count);
    }
    SceneJsonSlice children = {0};
    if (result == ENGINE_RESULT_OK && scene_json_find_array(object, FPS_JSON_KEY_CHILDREN, &children)) {
        result = validate_array(children, depth + FPS_U32_ONE, state);
    }
    return result;
}

static EngineResult validate_array(SceneJsonSlice array, uint32_t depth, FpsSceneIdentityState *state)
{
    size_t cursor = SIZE_ZERO;
    SceneJsonSlice object = {0};
    EngineResult result = scene_json_next_object(array, &cursor, &object);
    while (result == ENGINE_RESULT_OK) {
        result = validate_object(object, depth, state);
        if (result == ENGINE_RESULT_OK) { result = scene_json_next_object(array, &cursor, &object); }
    }
    return result == ENGINE_RESULT_ERR_NOT_FOUND ? ENGINE_RESULT_OK : result;
}

EngineResult fps_scene_identity_validate(const char *json_text, size_t text_length)
{
    if (json_text == NULL || text_length == SIZE_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SceneJsonSlice root = { json_text, text_length }, entities = {0};
    if (!scene_json_find_array(root, FPS_SCENE_IDENTITY_KEY_ENTITIES, &entities)) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    FpsSceneIdentityState state = {0};
    return validate_array(entities, FPS_U32_ZERO, &state);
}
