#include "physics/physics_2d/broadphase_grid_2d.h"
#include <string.h>

ENGINE_NODISCARD EngineResult broadphase_grid_2d_init(
    BroadphaseGrid2D *grid,
    float cell_size)
{
    if (grid == NULL || cell_size <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(grid, (int)PHYSICS_2D_U32_ZERO, sizeof(BroadphaseGrid2D));
    grid->cell_size = cell_size;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_grid_2d_clear(
    BroadphaseGrid2D *grid)
{
    if (grid == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->proxy_count = PHYSICS_2D_U32_ZERO;
    grid->pair_count = PHYSICS_2D_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_grid_2d_insert(
    BroadphaseGrid2D *grid,
    uint32_t body_index,
    EntityId entity,
    AABB3 aabb,
    uint32_t layer_index,
    bool is_trigger,
    bool is_dynamic)
{
    if (grid == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (grid->proxy_count >= PHYSICS_2D_MAX_BODIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = grid->proxy_count++;
    grid->proxies[idx] = (BroadphaseProxy2D){
        .body_index = body_index,
        .entity = entity,
        .aabb = aabb,
        .layer_index = layer_index,
        .is_trigger = is_trigger,
        .is_dynamic = is_dynamic
    };
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_grid_2d_find_pairs(
    BroadphaseGrid2D *grid,
    const CollisionMatrix *matrix)
{
    if (grid == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->pair_count = PHYSICS_2D_U32_ZERO;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < grid->proxy_count; ++i) {
        const BroadphaseProxy2D *pi = &grid->proxies[i];
        for (uint32_t j = i + PHYSICS_2D_U32_ONE; j < grid->proxy_count; ++j) {
            const BroadphaseProxy2D *pj = &grid->proxies[j];
            if (!pi->is_dynamic && !pj->is_dynamic) {
                continue;
            }
            if (matrix != NULL && !collision_matrix_can_collide(matrix, pi->layer_index, pj->layer_index)) {
                continue;
            }
            if (aabb3_intersects(pi->aabb, pj->aabb)) {
                if (grid->pair_count < PHYSICS_2D_MAX_PAIRS) {
                    grid->pairs[grid->pair_count++] = (BroadphasePair2D){
                        .body_a = pi->body_index,
                        .body_b = pj->body_index
                    };
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_grid_2d_get_pairs(
    const BroadphaseGrid2D *grid,
    const BroadphasePair2D **out_pairs,
    uint32_t *out_count)
{
    if (grid == NULL || out_pairs == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pairs = grid->pairs;
    *out_count = grid->pair_count;
    return ENGINE_RESULT_OK;
}
