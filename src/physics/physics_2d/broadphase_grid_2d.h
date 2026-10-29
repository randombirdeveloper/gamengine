#ifndef PHYSICS_PHYSICS_2D_BROADPHASE_GRID_2D_H
#define PHYSICS_PHYSICS_2D_BROADPHASE_GRID_2D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "physics/common/collision_layers.h"
#include "physics/physics_2d/physics_2d_defs.h"

typedef struct BroadphaseProxy2D {
    uint32_t body_index;
    EntityId entity;
    AABB3 aabb;
    uint32_t layer_index;
    bool is_trigger;
    bool is_dynamic;
} BroadphaseProxy2D;

typedef struct BroadphasePair2D {
    uint32_t body_a;
    uint32_t body_b;
} BroadphasePair2D;

typedef struct BroadphaseGrid2D {
    float cell_size;
    BroadphaseProxy2D proxies[PHYSICS_2D_MAX_BODIES];
    uint32_t proxy_count;
    BroadphasePair2D pairs[PHYSICS_2D_MAX_PAIRS];
    uint32_t pair_count;
} BroadphaseGrid2D;

ENGINE_NODISCARD EngineResult broadphase_grid_2d_init(
    BroadphaseGrid2D *grid,
    float cell_size);

ENGINE_NODISCARD EngineResult broadphase_grid_2d_clear(
    BroadphaseGrid2D *grid);

ENGINE_NODISCARD EngineResult broadphase_grid_2d_insert(
    BroadphaseGrid2D *grid,
    uint32_t body_index,
    EntityId entity,
    AABB3 aabb,
    uint32_t layer_index,
    bool is_trigger,
    bool is_dynamic);

ENGINE_NODISCARD EngineResult broadphase_grid_2d_find_pairs(
    BroadphaseGrid2D *grid,
    const CollisionMatrix *matrix);

ENGINE_NODISCARD EngineResult broadphase_grid_2d_get_pairs(
    const BroadphaseGrid2D *grid,
    const BroadphasePair2D **out_pairs,
    uint32_t *out_count);

#endif
