#include "scene/scene_manager.h"
#include <string.h>

EngineResult scene_manager_init(
    SceneManager *manager,
    Allocator *allocator,
    VfsContext *vfs)
{
    if (manager == NULL || allocator == NULL || vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    manager->allocator = allocator;
    manager->vfs = vfs;
    manager->is_scene_loaded = false;
    memset(manager->active_scene_name, SCENE_BYTE_ZERO, SCENE_MAX_NAME_LENGTH);

    return property_reflection_registry_init(&manager->reflection_registry, allocator);
}

EngineResult scene_manager_shutdown(
    SceneManager *manager)
{
    if (manager == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    property_reflection_registry_shutdown(&manager->reflection_registry);
    manager->allocator = NULL;
    manager->vfs = NULL;
    manager->is_scene_loaded = false;
    memset(manager->active_scene_name, SCENE_BYTE_ZERO, SCENE_MAX_NAME_LENGTH);

    return ENGINE_RESULT_OK;
}

EngineResult scene_manager_register_component(
    SceneManager *manager,
    ComponentTypeId type_id,
    const ComponentReflectionDesc *desc)
{
    if (manager == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    return property_reflection_register(&manager->reflection_registry, type_id, desc);
}

EngineResult scene_manager_load_scene(
    SceneManager *manager,
    EcsWorld *world,
    const char *scene_vfs_path)
{
    if (manager == NULL || world == NULL || scene_vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (manager->is_scene_loaded) {
        EngineResult unload_res = scene_manager_unload_scene(manager, world);
        if (unload_res != ENGINE_RESULT_OK) {
            return unload_res;
        }
    }

    EngineResult res = scene_serializer_load_from_vfs(
        world,
        &manager->reflection_registry,
        manager->vfs,
        scene_vfs_path,
        manager->allocator);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    manager->is_scene_loaded = true;
    scene_string_copy(manager->active_scene_name, SCENE_MAX_NAME_LENGTH, scene_vfs_path);

    return ENGINE_RESULT_OK;
}

EngineResult scene_manager_save_scene(
    SceneManager *manager,
    const EcsWorld *world,
    const char *scene_name,
    const char *scene_vfs_path)
{
    if (manager == NULL || world == NULL || scene_vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    SceneSerializeOptions options = {0};
    options.scene_name = scene_name;
    options.schema_version = SCENE_FORMAT_VERSION;

    return scene_serializer_save_to_vfs(
        world,
        &manager->reflection_registry,
        &options,
        manager->vfs,
        scene_vfs_path,
        manager->allocator);
}

EngineResult scene_manager_unload_scene(
    SceneManager *manager,
    EcsWorld *world)
{
    if (manager == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (size_t i = SCENE_INDEX_ZERO; i < world->entity_pool.capacity; i += SCENE_STEP_ONE) {
        if (world->entity_pool.alive_flags[i] == ECS_FLAG_ALIVE) {
            EntityId ent = {0};
            ent.index = (uint32_t)i;
            ent.generation = world->entity_pool.generations[i];
            engine_result_ignore(ecs_world_despawn(world, ent));
        }
    }

    manager->is_scene_loaded = false;
    memset(manager->active_scene_name, SCENE_BYTE_ZERO, SCENE_MAX_NAME_LENGTH);

    return ENGINE_RESULT_OK;
}

bool scene_manager_is_loaded(
    const SceneManager *manager)
{
    if (manager == NULL) {
        return false;
    }

    return manager->is_scene_loaded;
}

const char *scene_manager_get_active_name(
    const SceneManager *manager)
{
    if (manager == NULL) {
        return NULL;
    }

    return manager->active_scene_name;
}

PropertyReflectionRegistry *scene_manager_get_reflection_registry(
    SceneManager *manager)
{
    if (manager == NULL) {
        return NULL;
    }

    return &manager->reflection_registry;
}
