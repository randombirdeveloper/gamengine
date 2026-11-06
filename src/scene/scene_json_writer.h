#ifndef SCENE_SCENE_JSON_WRITER_H
#define SCENE_SCENE_JSON_WRITER_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "memory/allocator.h"
#include "scene/property_reflection.h"
#include "scene/scene_json_writer_defs.h"
#include "scene/scene_opaque_component_store.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult scene_json_writer_write_buffer(
    const EcsWorld *ecs,
    const PropertyReflectionRegistry *reflection,
    const SceneOpaqueComponentStore *opaque_store,
    const SceneSaveOptions *options,
    Allocator *allocator,
    char **out_json,
    size_t *out_len);

ENGINE_NODISCARD EngineResult scene_json_writer_save_vfs(
    const EcsWorld *ecs,
    const PropertyReflectionRegistry *reflection,
    const SceneOpaqueComponentStore *opaque_store,
    const SceneSaveOptions *options,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator);

#endif
