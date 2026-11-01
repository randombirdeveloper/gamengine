#include "host/host_scene.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/string_view.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"

EngineResult host_scene_new(
    EngineHost *host,
    const char *scene_name)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    EngineSubsystems *sub = host_get_subsystems(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    engine_result_ignore(scene_manager_unload_scene(mgr, world));
    if (sub != NULL && sub->has_world2d) {
        engine_result_ignore(world_2d_cleanup(&sub->world2d));
    }
    if (sub != NULL && sub->has_world3d) {
        engine_result_ignore(world_3d_cleanup(&sub->world3d));
    }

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

    EngineResult res = scene_manager_load_scene(mgr, world, scene_vfs_path);
    if (res == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }

    DungeonGame *dg = (DungeonGame *)host_get_dungeon_game(host);
    EngineBootstrap *boot = host_get_bootstrap(host);
    EngineSubsystems *sub = host_get_subsystems(host);
    if (boot != NULL && sub != NULL && mgr->allocator != NULL) {
        engine_result_ignore(scene_manager_unload_scene(mgr, world));
        if (sub->has_world2d) {
            engine_result_ignore(world_2d_cleanup(&sub->world2d));
        }
        if (sub->has_world3d) {
            engine_result_ignore(world_3d_cleanup(&sub->world3d));
        }
        bool is_dungeon = false;
        EngineResult json_res = dungeon_scene_bridge_load_ecs_vfs(
            world,
            sub->transform_type,
            sub->sprite_type,
            dg,
            &boot->vfs,
            string_view_from_cstr(scene_vfs_path),
            mgr->allocator,
            &is_dungeon);
        if (json_res == ENGINE_RESULT_OK) {
            host_set_dungeon_mode(host, is_dungeon);
            mgr->is_scene_loaded = true;
            scene_string_copy(mgr->active_scene_name, SCENE_MAX_NAME_LENGTH, scene_vfs_path);
            return ENGINE_RESULT_OK;
        }
    }

    return res;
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
