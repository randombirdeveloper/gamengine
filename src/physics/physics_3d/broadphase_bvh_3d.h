#ifndef PHYSICS_PHYSICS_3D_BROADPHASE_BVH_3D_H
#define PHYSICS_PHYSICS_3D_BROADPHASE_BVH_3D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/ray3.h"
#include "physics/physics_3d/physics_3d_defs.h"

typedef struct Bvh3DNode {
    AABB3 bounds;
    uint32_t collider_index;
    uint32_t left_child;
    uint32_t right_child;
    bool is_leaf;
} Bvh3DNode;

typedef struct BroadphaseBvh3D {
    Bvh3DNode nodes[PHYSICS_3D_MAX_BVH_NODES];
    uint32_t node_count;
    uint32_t root_index;
} BroadphaseBvh3D;

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_init(
    BroadphaseBvh3D *bvh);

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_clear(
    BroadphaseBvh3D *bvh);

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_insert(
    BroadphaseBvh3D *bvh,
    uint32_t collider_index,
    AABB3 bounds);

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_generate_pairs(
    const BroadphaseBvh3D *bvh,
    CollisionPair3D *pairs,
    uint32_t max_pairs,
    uint32_t *pair_count);

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_query_ray(
    const BroadphaseBvh3D *bvh,
    Ray3 ray,
    uint32_t *out_indices,
    uint32_t max_indices,
    uint32_t *hit_count);

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_refit(
    BroadphaseBvh3D *bvh,
    const AABB3 *leaf_bounds,
    uint32_t leaf_count);

#endif
