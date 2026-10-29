#ifndef SCENE_SCENE_TEMPLATE_H
#define SCENE_SCENE_TEMPLATE_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "scene/scene_template_defs.h"

ENGINE_NODISCARD EngineResult scene_template_generate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    SceneTemplateType template_type,
    size_t *out_spawned_count);

#endif
