#include "physics/physics_3d/broadphase_bvh_3d.h"
#include <string.h>

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_init(
    BroadphaseBvh3D *bvh)
{
    if (bvh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(bvh, (int)PHYSICS_3D_U32_ZERO, sizeof(BroadphaseBvh3D));
    bvh->root_index = PHYSICS_3D_INDEX_INVALID;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_clear(
    BroadphaseBvh3D *bvh)
{
    if (bvh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bvh->node_count = PHYSICS_3D_U32_ZERO;
    bvh->root_index = PHYSICS_3D_INDEX_INVALID;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_insert(
    BroadphaseBvh3D *bvh,
    uint32_t collider_index,
    AABB3 bounds)
{
    if (bvh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (bvh->node_count >= PHYSICS_3D_MAX_BVH_NODES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint32_t leaf_idx = bvh->node_count;
    bvh->node_count += PHYSICS_3D_U32_ONE;

    bvh->nodes[leaf_idx].bounds = bounds;
    bvh->nodes[leaf_idx].collider_index = collider_index;
    bvh->nodes[leaf_idx].left_child = PHYSICS_3D_INDEX_INVALID;
    bvh->nodes[leaf_idx].right_child = PHYSICS_3D_INDEX_INVALID;
    bvh->nodes[leaf_idx].is_leaf = true;

    if (bvh->root_index == PHYSICS_3D_INDEX_INVALID) {
        bvh->root_index = leaf_idx;
        return ENGINE_RESULT_OK;
    }

    if (bvh->node_count >= PHYSICS_3D_MAX_BVH_NODES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint32_t old_root = bvh->root_index;
    uint32_t new_parent = bvh->node_count;
    bvh->node_count += PHYSICS_3D_U32_ONE;

    bvh->nodes[new_parent].bounds = aabb3_merge(bvh->nodes[old_root].bounds, bounds);
    bvh->nodes[new_parent].collider_index = PHYSICS_3D_INDEX_INVALID;
    bvh->nodes[new_parent].left_child = old_root;
    bvh->nodes[new_parent].right_child = leaf_idx;
    bvh->nodes[new_parent].is_leaf = false;

    bvh->root_index = new_parent;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_generate_pairs(
    const BroadphaseBvh3D *bvh,
    CollisionPair3D *pairs,
    uint32_t max_pairs,
    uint32_t *pair_count)
{
    if (bvh == NULL || pairs == NULL || pair_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *pair_count = PHYSICS_3D_U32_ZERO;
    if (bvh->root_index == PHYSICS_3D_INDEX_INVALID || bvh->node_count < PHYSICS_3D_U32_TWO) {
        return ENGINE_RESULT_OK;
    }

    uint32_t stack_a[PHYSICS_3D_BVH_STACK_CAPACITY];
    uint32_t stack_b[PHYSICS_3D_BVH_STACK_CAPACITY];
    uint32_t stack_ptr = PHYSICS_3D_U32_ZERO;

    stack_a[stack_ptr] = bvh->root_index;
    stack_b[stack_ptr] = bvh->root_index;
    stack_ptr += PHYSICS_3D_U32_ONE;

    while (stack_ptr > PHYSICS_3D_U32_ZERO) {
        stack_ptr -= PHYSICS_3D_U32_ONE;
        uint32_t na = stack_a[stack_ptr];
        uint32_t nb = stack_b[stack_ptr];

        if (na == PHYSICS_3D_INDEX_INVALID || nb == PHYSICS_3D_INDEX_INVALID) {
            continue;
        }

        const Bvh3DNode *node_a = &bvh->nodes[na];
        const Bvh3DNode *node_b = &bvh->nodes[nb];

        if (na == nb) {
            if (node_a->is_leaf) {
                continue;
            }
            if (stack_ptr + PHYSICS_3D_U32_THREE <= PHYSICS_3D_BVH_STACK_CAPACITY) {
                stack_a[stack_ptr] = node_a->left_child;
                stack_b[stack_ptr] = node_a->left_child;
                stack_ptr += PHYSICS_3D_U32_ONE;

                stack_a[stack_ptr] = node_a->right_child;
                stack_b[stack_ptr] = node_a->right_child;
                stack_ptr += PHYSICS_3D_U32_ONE;

                stack_a[stack_ptr] = node_a->left_child;
                stack_b[stack_ptr] = node_a->right_child;
                stack_ptr += PHYSICS_3D_U32_ONE;
            }
            continue;
        }

        if (!aabb3_intersects(node_a->bounds, node_b->bounds)) {
            continue;
        }

        if (node_a->is_leaf && node_b->is_leaf) {
            if (*pair_count < max_pairs) {
                uint32_t ca = node_a->collider_index;
                uint32_t cb = node_b->collider_index;
                if (ca != cb) {
                    pairs[*pair_count].collider_a = ca < cb ? ca : cb;
                    pairs[*pair_count].collider_b = ca < cb ? cb : ca;
                    *pair_count += PHYSICS_3D_U32_ONE;
                }
            }
        } else if (node_a->is_leaf) {
            if (stack_ptr + PHYSICS_3D_U32_TWO <= PHYSICS_3D_BVH_STACK_CAPACITY) {
                stack_a[stack_ptr] = na;
                stack_b[stack_ptr] = node_b->left_child;
                stack_ptr += PHYSICS_3D_U32_ONE;
                stack_a[stack_ptr] = na;
                stack_b[stack_ptr] = node_b->right_child;
                stack_ptr += PHYSICS_3D_U32_ONE;
            }
        } else {
            if (stack_ptr + PHYSICS_3D_U32_TWO <= PHYSICS_3D_BVH_STACK_CAPACITY) {
                stack_a[stack_ptr] = node_a->left_child;
                stack_b[stack_ptr] = nb;
                stack_ptr += PHYSICS_3D_U32_ONE;
                stack_a[stack_ptr] = node_a->right_child;
                stack_b[stack_ptr] = nb;
                stack_ptr += PHYSICS_3D_U32_ONE;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_query_ray(
    const BroadphaseBvh3D *bvh,
    Ray3 ray,
    uint32_t *out_indices,
    uint32_t max_indices,
    uint32_t *hit_count)
{
    if (bvh == NULL || out_indices == NULL || hit_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *hit_count = PHYSICS_3D_U32_ZERO;
    if (bvh->root_index == PHYSICS_3D_INDEX_INVALID) {
        return ENGINE_RESULT_OK;
    }

    uint32_t stack[PHYSICS_3D_BVH_STACK_CAPACITY];
    uint32_t stack_ptr = PHYSICS_3D_U32_ZERO;
    stack[stack_ptr] = bvh->root_index;
    stack_ptr += PHYSICS_3D_U32_ONE;

    while (stack_ptr > PHYSICS_3D_U32_ZERO) {
        stack_ptr -= PHYSICS_3D_U32_ONE;
        uint32_t curr_idx = stack[stack_ptr];
        if (curr_idx == PHYSICS_3D_INDEX_INVALID) {
            continue;
        }

        const Bvh3DNode *node = &bvh->nodes[curr_idx];
        float t_min = PHYSICS_3D_FLOAT_ZERO;
        float t_max = PHYSICS_3D_FLOAT_ZERO;
        if (!ray3_intersect_aabb(ray, node->bounds, &t_min, &t_max)) {
            continue;
        }

        if (node->is_leaf) {
            if (*hit_count < max_indices) {
                out_indices[*hit_count] = node->collider_index;
                *hit_count += PHYSICS_3D_U32_ONE;
            }
        } else {
            if (stack_ptr + PHYSICS_3D_U32_TWO <= PHYSICS_3D_BVH_STACK_CAPACITY) {
                stack[stack_ptr] = node->left_child;
                stack_ptr += PHYSICS_3D_U32_ONE;
                stack[stack_ptr] = node->right_child;
                stack_ptr += PHYSICS_3D_U32_ONE;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult broadphase_bvh_3d_refit(
    BroadphaseBvh3D *bvh,
    const AABB3 *leaf_bounds,
    uint32_t leaf_count)
{
    if (bvh == NULL || (leaf_bounds == NULL && leaf_count > PHYSICS_3D_U32_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < bvh->node_count; i += PHYSICS_3D_U32_ONE) {
        Bvh3DNode *node = &bvh->nodes[i];
        if (node->is_leaf && node->collider_index < leaf_count) {
            node->bounds = leaf_bounds[node->collider_index];
        }
    }
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < bvh->node_count; i += PHYSICS_3D_U32_ONE) {
        Bvh3DNode *node = &bvh->nodes[i];
        if (!node->is_leaf &&
            node->left_child < bvh->node_count &&
            node->right_child < bvh->node_count) {
            node->bounds = aabb3_merge(
                bvh->nodes[node->left_child].bounds,
                bvh->nodes[node->right_child].bounds);
        }
    }
    return ENGINE_RESULT_OK;
}
