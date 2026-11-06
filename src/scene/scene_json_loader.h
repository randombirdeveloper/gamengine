#ifndef SCENE_SCENE_JSON_LOADER_H
#define SCENE_SCENE_JSON_LOADER_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "ecs/ecs_world.h"
#include "memory/allocator.h"
#include "scene/property_reflection.h"
#include "scene/scene_json_loader_defs.h"
#include "scene/scene_json_writer_defs.h"
#include "scene/scene_opaque_component_store.h"
#include "scene/scene_validation_report.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult scene_json_loader_populate_ecs(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    const char *json_text,
    size_t text_length);

ENGINE_NODISCARD EngineResult scene_json_loader_load_vfs(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    const VfsContext *vfs,
    StringView uri,
    Allocator *scratch_allocator);

ENGINE_NODISCARD EngineResult scene_json_loader_load_canonical(
    EcsWorld *ecs,
    const PropertyReflectionRegistry *reflection,
    SceneOpaqueComponentStore *out_opaque_store,
    SceneValidationReport *out_report,
    const SceneLoadOptions *options,
    const char *json_text,
    size_t text_length);

#endif
