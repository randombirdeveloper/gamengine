#ifndef PHYSICS_COMMON_COLLISION_LAYERS_H
#define PHYSICS_COMMON_COLLISION_LAYERS_H

#include "config/config_store.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "physics/common/physics_common_defs.h"

typedef struct CollisionMatrix {
    CollisionLayer layers[PHYSICS_MAX_LAYERS];
    uint32_t layer_count;
    CollisionMask matrix[PHYSICS_MAX_LAYERS];
} CollisionMatrix;

ENGINE_NODISCARD EngineResult collision_matrix_init(
    CollisionMatrix *matrix);

ENGINE_NODISCARD EngineResult collision_matrix_register_layer(
    CollisionMatrix *matrix,
    StringView name,
    uint32_t *out_layer_idx);

ENGINE_NODISCARD EngineResult collision_matrix_find_layer(
    const CollisionMatrix *matrix,
    StringView name,
    uint32_t *out_layer_idx);

ENGINE_NODISCARD EngineResult collision_matrix_set_collision(
    CollisionMatrix *matrix,
    uint32_t layer_a,
    uint32_t layer_b,
    bool can_collide);

bool collision_matrix_can_collide(
    const CollisionMatrix *matrix,
    uint32_t layer_a,
    uint32_t layer_b);

CollisionMask collision_matrix_get_mask(
    const CollisionMatrix *matrix,
    uint32_t layer_idx);

ENGINE_NODISCARD EngineResult collision_matrix_load_from_config(
    CollisionMatrix *matrix,
    const ConfigStore *store);

#endif
