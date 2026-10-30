#include "host/host_scene.h"
#include <string.h>
#include "core/core_defs.h"

EngineResult host_scene_new(
    EngineHost *host,
    const char *scene_name)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    engine_result_ignore(scene_manager_unload_scene(mgr, world));

    const char *name = (scene_name != NULL) ? scene_name : HOST_DEFAULT_SCENE_NAME;
    size_t len = strlen(name);
    size_t max_len = sizeof(mgr->active_scene_name) - HOST_SZ_ONE;
    if (len > max_len) {
        len = max_len;
    }
    memcpy(mgr->active_scene_name, name, len);
    mgr->active_scene_name[len] = HOST_CHAR_NULL;
    mgr->is_scene_loaded = true;

    return ENGINE_RESULT_OK;
}

EngineResult host_scene_load(
    EngineHost *host,
    const char *scene_vfs_path)
{
    if (host == NULL || scene_vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    return scene_manager_load_scene(mgr, world, scene_vfs_path);
}

EngineResult host_scene_save(
    EngineHost *host,
    const char *scene_vfs_path)
{
    if (host == NULL || scene_vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    const char *name = scene_manager_get_active_name(mgr);
    return scene_manager_save_scene(mgr, world, name, scene_vfs_path);
}

const char *host_scene_get_name(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_DEFAULT_SCENE_NAME;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) ? scene_manager_get_active_name(mgr) : HOST_DEFAULT_SCENE_NAME;
}

bool host_scene_is_loaded(const EngineHost *host)
{
    if (host == NULL) {
        return false;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) && scene_manager_is_loaded(mgr);
}

uint32_t host_scene_entity_count(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    EcsWorld *world = host_get_ecs_world((EngineHost *)host);
    return (world != NULL) ? (uint32_t)ecs_world_entity_count(world) : HOST_U32_ZERO;
}
