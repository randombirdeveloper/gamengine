#ifndef SCENE_SCENE_MANAGER_H
#define SCENE_SCENE_MANAGER_H

#include <stdbool.h>
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "memory/allocator.h"
#include "scene/property_reflection.h"
#include "scene/scene_defs.h"
#include "scene/scene_serializer.h"
#include "vfs/vfs_context.h"

typedef struct SceneManager {
    Allocator *allocator;
    VfsContext *vfs;
    PropertyReflectionRegistry reflection_registry;
    char active_scene_name[SCENE_MAX_NAME_LENGTH];
    bool is_scene_loaded;
} SceneManager;

EngineResult scene_manager_init(
    SceneManager *manager,
    Allocator *allocator,
    VfsContext *vfs);

EngineResult scene_manager_shutdown(
    SceneManager *manager);

EngineResult scene_manager_register_component(
    SceneManager *manager,
    ComponentTypeId type_id,
    const ComponentReflectionDesc *desc);

EngineResult scene_manager_load_scene(
    SceneManager *manager,
    EcsWorld *world,
    const char *scene_vfs_path);

EngineResult scene_manager_save_scene(
    SceneManager *manager,
    const EcsWorld *world,
    const char *scene_name,
    const char *scene_vfs_path);

EngineResult scene_manager_unload_scene(
    SceneManager *manager,
    EcsWorld *world);

bool scene_manager_is_loaded(
    const SceneManager *manager);

const char *scene_manager_get_active_name(
    const SceneManager *manager);

PropertyReflectionRegistry *scene_manager_get_reflection_registry(
    SceneManager *manager);

#endif
