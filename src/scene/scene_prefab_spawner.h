#ifndef SCENE_SCENE_PREFAB_SPAWNER_H
#define SCENE_SCENE_PREFAB_SPAWNER_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "math/math_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"
#include "scene/scene_prefab_spawner_defs.h"

typedef struct PrefabSpawnDesc {
    Vec3 position;
    Quat rotation;
    Vec3 scale;
    bool has_sprite;
    Sprite2DComponent sprite;
    bool has_mesh;
    StaticMesh3DComponent mesh;
} PrefabSpawnDesc;

ENGINE_NODISCARD EngineResult scene_prefab_spawner_spawn(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    ComponentTypeId mesh_type,
    const PrefabSpawnDesc *desc,
    EntityId *out_entity);

ENGINE_NODISCARD EngineResult scene_prefab_spawner_spawn_batch(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    ComponentTypeId mesh_type,
    const PrefabSpawnDesc *descs,
    size_t count,
    EntityId *out_entities);

#endif
