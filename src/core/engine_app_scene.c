#include "core/engine_app_scene.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_app_state_types.h"
#include "core/engine_game_runtime.h"
#include "core/game_module_loader_defs.h"
#include "platform/backend_mock/mock_dynamic_library.h"
#include "platform/backend_sdl3/sdl3_dynamic_library.h"
#include "scene/scene_json_loader.h"
#include "scene/scene_json_reader.h"
#include "vfs/vfs_context.h"

static void build_host_services(EngineApp *app, EngineGameHostServices *out_services)
{
    out_services->struct_size = sizeof(EngineGameHostServices);
    out_services->abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    out_services->abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
    out_services->allocator = app->allocator;
    out_services->window = &app->window;
    out_services->input_mgr = app->input_mgr;
    out_services->audio_engine = app->audio_engine;
    out_services->i18n = app->bootstrap.i18n;
    out_services->ecs = &app->subsystems.ecs;
    out_services->vfs = &app->bootstrap.vfs;
    out_services->is_headless = app->is_headless;
    out_services->seed = ENGINE_GAME_RUNTIME_DEFAULT_SEED;
}

static EngineResult try_load_game_module(EngineApp *app, const char *module_name, StringView scene_uri)
{
    if (app == NULL || app->game_runtime == NULL || module_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineGameHostServices services = {0};
    build_host_services(app, &services);
    DynamicLibraryVTable dl_vt = app->is_headless ? mock_dynamic_library_vtable() : sdl3_dynamic_library_vtable();
    void *dl_state = app->is_headless ? app->platform_backend : NULL;
    EngineResult res = engine_game_runtime_load_module(app->game_runtime, module_name, &dl_vt, dl_state, &services);
    if (res == ENGINE_RESULT_OK) {
        char uri_buf[ENGINE_GAME_RUNTIME_PATH_MAX_LEN] = {0};
        if (scene_uri.length_bytes < sizeof(uri_buf)) {
            memcpy(uri_buf, scene_uri.bytes, scene_uri.length_bytes);
            uri_buf[scene_uri.length_bytes] = CHAR_NULL_TERMINATOR;
            engine_result_ignore(engine_game_runtime_load_scene(app->game_runtime, uri_buf));
        }
    }
    return res;
}

static EngineResult load_scene(EngineApp *app, StringView uri, const char *override_game)
{
    uint8_t *bytes = NULL;
    size_t byte_count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(&app->bootstrap.vfs, uri, app->allocator, &bytes, &byte_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = scene_json_loader_populate_ecs(&app->subsystems.ecs, app->subsystems.transform_type,
        app->subsystems.sprite_type, (const char *)bytes, byte_count);

    const char *module_to_load = override_game;
    char mod_buf[ENGINE_GAME_RUNTIME_NAME_MAX_LEN] = {0};
    if (module_to_load == NULL) {
        SceneJsonSlice val = {0};
        if (scene_json_find_value((SceneJsonSlice){(const char *)bytes, byte_count}, SCENE_JSON_KEY_GAME_MODULE, &val)) {
            if (val.length < sizeof(mod_buf)) {
                memcpy(mod_buf, val.data, val.length);
                mod_buf[val.length] = CHAR_NULL_TERMINATOR;
                module_to_load = mod_buf;
            }
        }
    }
    if (module_to_load != NULL && module_to_load[INDEX_FIRST] != CHAR_NULL_TERMINATOR) {
        engine_result_ignore(try_load_game_module(app, module_to_load, uri));
    }
    engine_result_ignore(allocator_free(app->allocator, bytes, byte_count));
    return status;
}

EngineResult engine_app_load_startup_scene(EngineApp *app, int argc, char **argv)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const char *game_arg = engine_bootstrap_get_arg_value(argc, argv, ENGINE_APP_FLAG_GAME);
    const char *scene_argument = engine_bootstrap_get_arg_value(argc, argv, ENGINE_APP_FLAG_SCENE);
    if (scene_argument != NULL) {
        return load_scene(app, string_view_from_cstr(scene_argument), game_arg);
    }
    if (app->is_headless) {
        return ENGINE_RESULT_OK;
    }
    StringView configured_scene = string_view_empty();
    if (app->bootstrap.config_store != NULL) {
        engine_result_ignore(config_store_get_string(app->bootstrap.config_store,
            string_view_from_cstr(ENGINE_APP_CFG_KEY_INIT_SCENE), &configured_scene));
    }
    StringView candidates[] = {
        configured_scene,
        string_view_from_cstr(ENGINE_APP_URI_MAIN_SCENE)
    };
    for (size_t candidate_index = INDEX_FIRST; candidate_index < sizeof(candidates) / sizeof(candidates[INDEX_FIRST]); candidate_index += INDEX_STEP) {
        if (string_view_is_empty(candidates[candidate_index])) {
            continue;
        }
        EngineResult status = load_scene(app, candidates[candidate_index], game_arg);
        if (status != ENGINE_RESULT_ERR_NOT_FOUND) {
            return status;
        }
    }
    return ENGINE_RESULT_OK;
}
