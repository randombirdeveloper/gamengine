#include "host/host_scene.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/string_view.h"
#include "host/host_internal.h"
#include "scene/scene_json_loader.h"
#include "scene/scene_json_writer.h"
#include "scene/scene_migration_registry_defs.h"

EngineResult host_scene_new(
    EngineHost *host,
    const char *scene_name)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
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
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EngineResult res = scene_manager_load_scene(mgr, world, scene_vfs_path);
    if (res == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }

    EngineBootstrap *boot = host_internal_get_bootstrap(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (boot != NULL && sub != NULL && mgr->allocator != NULL) {
        engine_result_ignore(scene_manager_unload_scene(mgr, world));
        if (sub->has_world2d) {
            engine_result_ignore(world_2d_cleanup(&sub->world2d));
        }
        if (sub->has_world3d) {
            engine_result_ignore(world_3d_cleanup(&sub->world3d));
        }
        EngineResult json_res = scene_json_loader_load_vfs(
            world,
            sub->transform_type,
            sub->sprite_type,
            &boot->vfs,
            string_view_from_cstr(scene_vfs_path),
            mgr->allocator);
        if (json_res == ENGINE_RESULT_OK) {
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
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    const char *name = scene_manager_get_active_name(mgr);
    if (string_view_ends_with(string_view_from_cstr(scene_vfs_path), string_view_from_cstr(SCENE_WRITER_JSON_EXT))) {
        EngineBootstrap *boot = host_internal_get_bootstrap(host);
        if (boot != NULL && mgr->allocator != NULL) {
            SceneSaveOptions opts = {.scene_id = name, .schema_version = SCENE_WRITER_DEFAULT_SCHEMA_VERSION, .create_backup = true};
            return scene_json_writer_save_vfs(world, &mgr->reflection_registry, NULL, &opts, &boot->vfs, scene_vfs_path, mgr->allocator);
        }
    }
    return scene_manager_save_scene(mgr, world, name, scene_vfs_path);
}

const char *host_scene_get_name(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_DEFAULT_SCENE_NAME;
    }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) ? scene_manager_get_active_name(mgr) : HOST_DEFAULT_SCENE_NAME;
}

bool host_scene_is_loaded(const EngineHost *host)
{
    if (host == NULL) {
        return false;
    }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) && scene_manager_is_loaded(mgr);
}

uint32_t host_scene_entity_count(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    EcsWorld *world = host_internal_get_ecs_world((EngineHost *)host);
    return (world != NULL) ? (uint32_t)ecs_world_entity_count(world) : HOST_U32_ZERO;
}

EngineResult host_scene_validate(
    EngineHost *host,
    const char *scene_vfs_path,
    SceneValidationReport *out_report)
{
    if (host == NULL || scene_vfs_path == NULL || out_report == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult init_res = scene_validation_report_init(out_report);
    if (init_res != ENGINE_RESULT_OK) {
        return init_res;
    }

    EngineBootstrap *boot = host_internal_get_bootstrap(host);
    SceneManager *mgr = host_internal_get_scene_manager(host);
    if (boot == NULL || mgr == NULL || mgr->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    uint8_t *file_data = NULL;
    size_t file_size = SIZE_ZERO;
    EngineResult read_res = vfs_context_read_entire_file(
        &boot->vfs, string_view_from_cstr(scene_vfs_path), mgr->allocator, &file_data, &file_size);
    if (read_res != ENGINE_RESULT_OK) {
        scene_validation_report_add_error(out_report);
        return read_res;
    }

    EcsWorld temp_world = {0};
    EngineResult world_res = ecs_world_init(&temp_world, mgr->allocator, HOST_ENTITIES_MAX_CAPACITY);
    if (world_res == ENGINE_RESULT_OK) {
        SceneLoadOptions opts = {
            .allow_partial_load = true,
            .preserve_unknown_components = false,
            .expected_schema_version = SCENE_SCHEMA_VERSION_3
        };
        engine_result_ignore(scene_json_loader_load_canonical(
            &temp_world, &mgr->reflection_registry, NULL, out_report, &opts, (const char *)file_data, file_size));
        ecs_world_cleanup(&temp_world);
    }

    engine_result_ignore(allocator_free(mgr->allocator, file_data, file_size));
    return ENGINE_RESULT_OK;
}
