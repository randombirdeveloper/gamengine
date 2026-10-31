#include "scene/scene_hierarchy.h"
#include "ecs/ecs_query.h"
#include "math/mat4.h"
#include "math/transform3d.h"

static void update_subtree_depths(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    EntityId node,
    uint32_t depth)
{
    if (depth >= SCENE_MAX_HIERARCHY_DEPTH || !entity_id_is_valid(node)) {
        return;
    }
    HierarchyComponent *hier = (HierarchyComponent *)ecs_world_get_mut(world, node, hierarchy_type_id);
    if (hier == NULL) {
        return;
    }
    hier->depth_level = depth;
    EntityId child = hier->first_child;
    while (entity_id_is_valid(child)) {
        const HierarchyComponent *ch = (const HierarchyComponent *)ecs_world_get(world, child, hierarchy_type_id);
        EntityId next = (ch != NULL) ? ch->next_sibling : ENTITY_ID_INVALID;
        update_subtree_depths(world, hierarchy_type_id, child, depth + SCENE_STEP_ONE);
        child = next;
    }
}

EngineResult scene_hierarchy_attach_child(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    EntityId parent,
    EntityId child)
{
    if (world == NULL || !entity_id_is_valid(parent) || !entity_id_is_valid(child)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (entity_id_equal(parent, child)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (!ecs_world_is_alive(world, parent) || !ecs_world_is_alive(world, child)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }

    HierarchyComponent *child_hier = (HierarchyComponent *)ecs_world_get_mut(
        world, child, hierarchy_type_id);
    if (child_hier == NULL) {
        HierarchyComponent new_child = {0};
        new_child.parent = ENTITY_ID_INVALID;
        new_child.first_child = ENTITY_ID_INVALID;
        new_child.next_sibling = ENTITY_ID_INVALID;
        new_child.depth_level = SCENE_DEPTH_ROOT;
        EngineResult attach_res = ecs_world_attach(
            world, child, hierarchy_type_id, &new_child);
        if (attach_res != ENGINE_RESULT_OK) {
            return attach_res;
        }
        child_hier = (HierarchyComponent *)ecs_world_get_mut(
            world, child, hierarchy_type_id);
    } else if (entity_id_is_valid(child_hier->parent)) {
        scene_hierarchy_detach_child(world, hierarchy_type_id, child);
    }

    HierarchyComponent *parent_hier = (HierarchyComponent *)ecs_world_get_mut(
        world, parent, hierarchy_type_id);
    if (parent_hier == NULL) {
        HierarchyComponent new_parent = {0};
        new_parent.parent = ENTITY_ID_INVALID;
        new_parent.first_child = ENTITY_ID_INVALID;
        new_parent.next_sibling = ENTITY_ID_INVALID;
        new_parent.depth_level = SCENE_DEPTH_ROOT;
        EngineResult attach_res = ecs_world_attach(
            world, parent, hierarchy_type_id, &new_parent);
        if (attach_res != ENGINE_RESULT_OK) {
            return attach_res;
        }
        parent_hier = (HierarchyComponent *)ecs_world_get_mut(
            world, parent, hierarchy_type_id);
    }

    child_hier->parent = parent;
    child_hier->next_sibling = parent_hier->first_child;
    parent_hier->first_child = child;
    update_subtree_depths(world, hierarchy_type_id, child, parent_hier->depth_level + SCENE_STEP_ONE);

    return ENGINE_RESULT_OK;
}

EngineResult scene_hierarchy_detach_child(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    EntityId child)
{
    if (world == NULL || !entity_id_is_valid(child)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (!ecs_world_is_alive(world, child)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }

    HierarchyComponent *child_hier = (HierarchyComponent *)ecs_world_get_mut(
        world, child, hierarchy_type_id);
    if (child_hier == NULL || !entity_id_is_valid(child_hier->parent)) {
        return ENGINE_RESULT_OK;
    }

    EntityId parent_id = child_hier->parent;
    HierarchyComponent *parent_hier = (HierarchyComponent *)ecs_world_get_mut(
        world, parent_id, hierarchy_type_id);

    if (parent_hier != NULL) {
        if (entity_id_equal(parent_hier->first_child, child)) {
            parent_hier->first_child = child_hier->next_sibling;
        } else {
            EntityId current = parent_hier->first_child;
            while (entity_id_is_valid(current)) {
                HierarchyComponent *curr_hier = (HierarchyComponent *)ecs_world_get_mut(
                    world, current, hierarchy_type_id);
                if (curr_hier == NULL) {
                    break;
                }
                if (entity_id_equal(curr_hier->next_sibling, child)) {
                    curr_hier->next_sibling = child_hier->next_sibling;
                    break;
                }
                current = curr_hier->next_sibling;
            }
        }
    }

    child_hier->parent = ENTITY_ID_INVALID;
    child_hier->next_sibling = ENTITY_ID_INVALID;
    update_subtree_depths(world, hierarchy_type_id, child, SCENE_DEPTH_ROOT);

    return ENGINE_RESULT_OK;
}

EngineResult scene_hierarchy_propagate_transforms(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    ComponentTypeId transform_type_id,
    ComponentTypeId world_transform_type_id,
    Allocator *scratch_allocator)
{
    if (world == NULL || scratch_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    ComponentTypeId hier_includes[SCENE_HIER_QUERY_COUNT] = {
        hierarchy_type_id,
        transform_type_id,
        world_transform_type_id
    };
    EcsQuery hier_query = {0};
    EngineResult q_res = ecs_query_init(
        &hier_query, world, hier_includes, SCENE_HIER_QUERY_COUNT, NULL, SCENE_COUNT_ZERO);
    if (q_res != ENGINE_RESULT_OK) {
        return q_res;
    }

    size_t hier_count = ecs_query_driver_count(&hier_query);
    if (hier_count > SCENE_COUNT_ZERO) {
        size_t alloc_bytes = hier_count * sizeof(EntityId);
        EntityId *entities = NULL;
        EngineResult a_res = allocator_alloc(
            scratch_allocator, alloc_bytes, _Alignof(EntityId), (void **)&entities);
        if (a_res != ENGINE_RESULT_OK || entities == NULL) {
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }

        EntityId *sorted = NULL;
        a_res = allocator_alloc(
            scratch_allocator, alloc_bytes, _Alignof(EntityId), (void **)&sorted);
        if (a_res != ENGINE_RESULT_OK || sorted == NULL) {
            engine_result_ignore(allocator_free(scratch_allocator, entities, alloc_bytes));
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }

        size_t collected = SCENE_COUNT_ZERO;
        EntityId q_ent = {0};
        while (ecs_query_next(&hier_query, &q_ent) && collected < hier_count) {
            entities[collected] = q_ent;
            collected += SCENE_STEP_ONE;
        }

        uint32_t counts[SCENE_MAX_HIERARCHY_DEPTH] = {0};
        for (size_t i = SCENE_INDEX_ZERO; i < collected; i += SCENE_STEP_ONE) {
            const HierarchyComponent *h = (const HierarchyComponent *)ecs_world_get(
                world, entities[i], hierarchy_type_id);
            uint32_t depth = (h != NULL && h->depth_level < SCENE_MAX_HIERARCHY_DEPTH)
                ? h->depth_level : SCENE_DEPTH_ROOT;
            counts[depth] += SCENE_COUNT_ONE;
        }

        uint32_t offsets[SCENE_MAX_HIERARCHY_DEPTH] = {0};
        uint32_t current_offset = SCENE_COUNT_ZERO;
        for (size_t d = SCENE_INDEX_ZERO; d < SCENE_MAX_HIERARCHY_DEPTH; d += SCENE_STEP_ONE) {
            offsets[d] = current_offset;
            current_offset += counts[d];
        }

        for (size_t i = SCENE_INDEX_ZERO; i < collected; i += SCENE_STEP_ONE) {
            const HierarchyComponent *h = (const HierarchyComponent *)ecs_world_get(
                world, entities[i], hierarchy_type_id);
            uint32_t depth = (h != NULL && h->depth_level < SCENE_MAX_HIERARCHY_DEPTH)
                ? h->depth_level : SCENE_DEPTH_ROOT;
            sorted[offsets[depth]] = entities[i];
            offsets[depth] += SCENE_COUNT_ONE;
        }

        for (size_t i = SCENE_INDEX_ZERO; i < collected; i += SCENE_STEP_ONE) {
            EntityId ent = sorted[i];
            const Transform3D *tf = (const Transform3D *)ecs_world_get(
                world, ent, transform_type_id);
            WorldTransform *wt = (WorldTransform *)ecs_world_get_mut(
                world, ent, world_transform_type_id);
            const HierarchyComponent *h = (const HierarchyComponent *)ecs_world_get(
                world, ent, hierarchy_type_id);

            if (tf == NULL || wt == NULL) {
                continue;
            }

            Mat4 local_mat = transform3d_to_mat4(tf);
            if (h == NULL || !entity_id_is_valid(h->parent) || h->depth_level == SCENE_DEPTH_ROOT) {
                wt->matrix = local_mat;
            } else {
                const WorldTransform *p_wt = (const WorldTransform *)ecs_world_get(
                    world, h->parent, world_transform_type_id);
                if (p_wt != NULL) {
                    wt->matrix = mat4_mul(p_wt->matrix, local_mat);
                } else {
                    wt->matrix = local_mat;
                }
            }
        }

        engine_result_ignore(allocator_free(scratch_allocator, sorted, alloc_bytes));
        engine_result_ignore(allocator_free(scratch_allocator, entities, alloc_bytes));
    }

    ComponentTypeId root_includes[SCENE_ROOT_QUERY_COUNT] = {
        transform_type_id,
        world_transform_type_id
    };
    ComponentTypeId root_excludes[SCENE_EXCLUDES_COUNT] = {
        hierarchy_type_id
    };
    EcsQuery root_query = {0};
    q_res = ecs_query_init(
        &root_query, world, root_includes, SCENE_ROOT_QUERY_COUNT, root_excludes, SCENE_EXCLUDES_COUNT);
    if (q_res == ENGINE_RESULT_OK) {
        EntityId r_ent = {0};
        while (ecs_query_next(&root_query, &r_ent)) {
            const Transform3D *tf = (const Transform3D *)ecs_world_get(
                world, r_ent, transform_type_id);
            WorldTransform *wt = (WorldTransform *)ecs_world_get_mut(
                world, r_ent, world_transform_type_id);
            if (tf != NULL && wt != NULL) {
                wt->matrix = transform3d_to_mat4(tf);
            }
        }
    }

    return ENGINE_RESULT_OK;
}
