#include "scene/scene_commands.h"
#include <string.h>
#include "math/transform3d.h"
#include "scene/scene_hierarchy.h"

EngineResult scene_cmd_spawn_entity(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    const Transform3D *initial_transform,
    EntityId *out_entity)
{
    if (world == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EntityId ent = ENTITY_ID_INVALID;
    EngineResult res = ecs_world_spawn(world, &ent);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    Transform3D t = (initial_transform != NULL) ? *initial_transform : transform3d_identity();
    res = ecs_world_attach(world, ent, transform_type_id, &t);
    if (res != ENGINE_RESULT_OK) {
        EngineResult despawn_res = ecs_world_despawn(world, ent);
        (void)despawn_res;
        return res;
    }
    *out_entity = ent;
    return ENGINE_RESULT_OK;
}

EngineResult scene_cmd_despawn_entity(
    EcsWorld *world,
    EntityId entity)
{
    if (world == NULL || !entity_id_is_valid(entity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    return ecs_world_despawn(world, entity);
}

EngineResult scene_cmd_set_transform(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    const Transform3D *new_transform,
    Transform3D *out_old_transform)
{
    if (world == NULL || !entity_id_is_valid(entity) || new_transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    Transform3D *cur = (Transform3D *)ecs_world_get_mut(world, entity, transform_type_id);
    if (cur == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (out_old_transform != NULL) {
        *out_old_transform = *cur;
    }
    *cur = *new_transform;
    return ENGINE_RESULT_OK;
}

EngineResult scene_cmd_reparent(
    EcsWorld *world,
    ComponentTypeId hier_type_id,
    EntityId entity,
    EntityId new_parent,
    EntityId *out_old_parent)
{
    if (world == NULL || !entity_id_is_valid(entity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    const HierarchyComponent *hier = (const HierarchyComponent *)ecs_world_get(world, entity, hier_type_id);
    if (out_old_parent != NULL) {
        *out_old_parent = (hier != NULL) ? hier->parent : ENTITY_ID_INVALID;
    }
    if (!entity_id_is_valid(new_parent)) {
        if (hier != NULL && entity_id_is_valid(hier->parent)) {
            return scene_hierarchy_detach_child(world, hier_type_id, entity);
        }
        return ENGINE_RESULT_OK;
    }
    return scene_hierarchy_attach_child(world, hier_type_id, new_parent, entity);
}

EngineResult scene_cmd_duplicate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    EntityId source_entity,
    EntityId *out_duplicate)
{
    if (world == NULL || !entity_id_is_valid(source_entity) || out_duplicate == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, source_entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    const Transform3D *src_t = (const Transform3D *)ecs_world_get(world, source_entity, transform_type_id);
    EntityId dup = ENTITY_ID_INVALID;
    EngineResult res = scene_cmd_spawn_entity(world, transform_type_id, src_t, &dup);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    const HierarchyComponent *src_hier = (const HierarchyComponent *)ecs_world_get(world, source_entity, hier_type_id);
    if (src_hier != NULL && entity_id_is_valid(src_hier->parent)) {
        (void)scene_hierarchy_attach_child(world, hier_type_id, src_hier->parent, dup);
    }
    *out_duplicate = dup;
    return ENGINE_RESULT_OK;
}
