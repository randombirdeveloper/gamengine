#ifndef SCENE_SCENE_SERIALIZER_H
#define SCENE_SCENE_SERIALIZER_H

#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "memory/allocator.h"
#include "scene/property_reflection.h"
#include "scene/scene_defs.h"
#include "vfs/vfs_context.h"

typedef struct SceneSerializeOptions {
    const char *scene_name;
    uint32_t schema_version;
} SceneSerializeOptions;

EngineResult scene_serializer_save_to_buffer(
    const EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const SceneSerializeOptions *options,
    Allocator *allocator,
    void **out_buffer,
    size_t *out_size);

EngineResult scene_serializer_load_from_buffer(
    EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const void *buffer,
    size_t size,
    Allocator *scratch_allocator);

EngineResult scene_serializer_save_to_vfs(
    const EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const SceneSerializeOptions *options,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator);

EngineResult scene_serializer_load_from_vfs(
    EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator);

#endif
