#include "physics/common/collision_layers.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult collision_matrix_init(
    CollisionMatrix *matrix)
{
    if (matrix == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(matrix, (int)PHYSICS_U32_ZERO, sizeof(CollisionMatrix));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collision_matrix_find_layer(
    const CollisionMatrix *matrix,
    StringView name,
    uint32_t *out_layer_idx)
{
    if (matrix == NULL || string_view_is_empty(name) || out_layer_idx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint64_t target_hash = hash_fnv1a64_string_view(name);
    for (uint32_t i = PHYSICS_U32_ZERO; i < matrix->layer_count; ++i) {
        if (matrix->layers[i].name_hash == target_hash) {
            StringView existing = string_view_from_parts(matrix->layers[i].name, strlen(matrix->layers[i].name));
            if (string_view_equals(existing, name)) {
                *out_layer_idx = i;
                return ENGINE_RESULT_OK;
            }
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

ENGINE_NODISCARD EngineResult collision_matrix_register_layer(
    CollisionMatrix *matrix,
    StringView name,
    uint32_t *out_layer_idx)
{
    if (matrix == NULL || string_view_is_empty(name) || out_layer_idx == NULL ||
        name.length_bytes >= PHYSICS_MAX_LAYER_NAME) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t existing = PHYSICS_U32_ZERO;
    if (engine_result_is_ok(collision_matrix_find_layer(matrix, name, &existing))) {
        *out_layer_idx = existing;
        return ENGINE_RESULT_OK;
    }
    if (matrix->layer_count >= PHYSICS_MAX_LAYERS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint32_t idx = matrix->layer_count++;
    CollisionLayer *layer = &matrix->layers[idx];
    memcpy(layer->name, name.bytes, name.length_bytes);
    layer->name[name.length_bytes] = PHYSICS_CHAR_NULL_TERMINATOR;
    layer->name_hash = hash_fnv1a64_string_view(name);
    layer->index = idx;

    matrix->matrix[idx] = PHYSICS_LAYER_ALL;
    for (uint32_t i = PHYSICS_U32_ZERO; i < idx; ++i) {
        matrix->matrix[i] |= ((CollisionMask)PHYSICS_U32_ONE << idx);
    }
    layer->mask = matrix->matrix[idx];
    *out_layer_idx = idx;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collision_matrix_set_collision(
    CollisionMatrix *matrix,
    uint32_t layer_a,
    uint32_t layer_b,
    bool can_collide)
{
    if (matrix == NULL || layer_a >= matrix->layer_count || layer_b >= matrix->layer_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (can_collide) {
        matrix->matrix[layer_a] |= ((CollisionMask)PHYSICS_U32_ONE << layer_b);
        matrix->matrix[layer_b] |= ((CollisionMask)PHYSICS_U32_ONE << layer_a);
    } else {
        matrix->matrix[layer_a] &= ~((CollisionMask)PHYSICS_U32_ONE << layer_b);
        matrix->matrix[layer_b] &= ~((CollisionMask)PHYSICS_U32_ONE << layer_a);
    }
    matrix->layers[layer_a].mask = matrix->matrix[layer_a];
    matrix->layers[layer_b].mask = matrix->matrix[layer_b];
    return ENGINE_RESULT_OK;
}

bool collision_matrix_can_collide(
    const CollisionMatrix *matrix,
    uint32_t layer_a,
    uint32_t layer_b)
{
    if (matrix == NULL || layer_a >= matrix->layer_count || layer_b >= matrix->layer_count) {
        return false;
    }
    return (matrix->matrix[layer_a] & ((CollisionMask)PHYSICS_U32_ONE << layer_b)) != PHYSICS_U32_ZERO;
}

CollisionMask collision_matrix_get_mask(
    const CollisionMatrix *matrix,
    uint32_t layer_idx)
{
    if (matrix == NULL || layer_idx >= matrix->layer_count) {
        return PHYSICS_LAYER_NONE;
    }
    return matrix->matrix[layer_idx];
}

ENGINE_NODISCARD EngineResult collision_matrix_load_from_config(
    CollisionMatrix *matrix,
    const ConfigStore *store)
{
    if (matrix == NULL || store == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = collision_matrix_init(matrix);
    if (engine_result_is_error(res)) return res;

    StringView key = string_view_from_parts(PHYSICS_CONFIG_LAYERS_PATH, strlen(PHYSICS_CONFIG_LAYERS_PATH));
    const ConfigValue *elements = NULL;
    size_t count = PHYSICS_U32_ZERO;
    res = config_store_get_array(store, key, &elements, &count);
    if (engine_result_is_error(res)) {
        return res;
    }

    for (size_t i = PHYSICS_U32_ZERO; i < count; ++i) {
        if (elements[i].type == CONFIG_VALUE_TYPE_STRING) {
            uint32_t dummy = PHYSICS_U32_ZERO;
            res = collision_matrix_register_layer(matrix, elements[i].string_val, &dummy);
            if (engine_result_is_error(res)) return res;
        }
    }
    return ENGINE_RESULT_OK;
}
