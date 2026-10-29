#include "scene/scene_prefab_spawner.h"
#include <string.h>
#include "math/transform3d.h"

ENGINE_NODISCARD EngineResult scene_prefab_spawner_spawn(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    ComponentTypeId mesh_type,
    const PrefabSpawnDesc *desc,
    EntityId *out_entity)
{
    if (ecs == NULL || desc == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EntityId ent;
    EngineResult res = ecs_world_spawn(ecs, &ent);
    if (engine_result_is_error(res)) {
        return res;
    }

    Transform3D tf = {
        .position = desc->position,
        .rotation = desc->rotation,
        .scale = desc->scale
    };
    res = ecs_world_attach(ecs, ent, transform_type, &tf);
    if (engine_result_is_error(res)) {
        engine_result_ignore(ecs_world_despawn(ecs, ent));
        return res;
    }

    if (desc->has_sprite) {
        res = ecs_world_attach(ecs, ent, sprite_type, &desc->sprite);
        if (engine_result_is_error(res)) {
            engine_result_ignore(ecs_world_despawn(ecs, ent));
            return res;
        }
    }

    if (desc->has_mesh) {
        res = ecs_world_attach(ecs, ent, mesh_type, &desc->mesh);
        if (engine_result_is_error(res)) {
            engine_result_ignore(ecs_world_despawn(ecs, ent));
            return res;
        }
    }

    *out_entity = ent;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult scene_prefab_spawner_spawn_batch(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    ComponentTypeId mesh_type,
    const PrefabSpawnDesc *descs,
    size_t count,
    EntityId *out_entities)
{
    if (ecs == NULL || descs == NULL || (count > PREFAB_SPAWNER_COUNT_ZERO && out_entities == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = PREFAB_SPAWNER_INDEX_ZERO; i < count; i += PREFAB_SPAWNER_STEP_ONE) {
        EngineResult res = scene_prefab_spawner_spawn(
            ecs,
            transform_type,
            sprite_type,
            mesh_type,
            &descs[i],
            &out_entities[i]);
        if (engine_result_is_error(res)) {
            for (size_t j = PREFAB_SPAWNER_INDEX_ZERO; j < i; j += PREFAB_SPAWNER_STEP_ONE) {
                engine_result_ignore(ecs_world_despawn(ecs, out_entities[j]));
            }
            return res;
        }
    }
    return ENGINE_RESULT_OK;
}
