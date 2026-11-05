#include "core/engine_app_scene.h"
#include "core/engine_app_state_types.h"
#include "game/dungeon_scene_bridge.h"

static EngineResult start_fps_scene(EngineApp *app, StringView uri)
{
    GameRegistryContext context = {0};
    context.allocator = app->allocator;
    context.window = &app->window;
    context.input_mgr = app->input_mgr;
    context.audio_engine = app->audio_engine;
    context.i18n = app->bootstrap.i18n;
    context.ecs = &app->subsystems.ecs;
    context.transform_type = app->subsystems.transform_type;
    context.sprite_type = app->subsystems.sprite_type;
    context.vfs = &app->bootstrap.vfs;
    context.is_headless = app->is_headless;
    EngineResult status = game_registry_create(&context, &app->game_modules, &app->game_registry);
    if (status == ENGINE_RESULT_OK) {
        status = game_registry_load_scene(app->game_registry, uri, NULL);
    }
    return status;
}

static EngineResult load_scene(EngineApp *app, StringView uri)
{
    uint8_t *bytes = NULL;
    size_t byte_count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(&app->bootstrap.vfs, uri, app->allocator, &bytes, &byte_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    bool is_external = dungeon_scene_bridge_is_external_scene((const char *)bytes, byte_count);
    if (!is_external) {
        status = scene_json_loader_populate_ecs(&app->subsystems.ecs, app->subsystems.transform_type,
            app->subsystems.sprite_type, (const char *)bytes, byte_count);
    }
    engine_result_ignore(allocator_free(app->allocator, bytes, byte_count));
    return is_external ? start_fps_scene(app, uri) : status;
}

EngineResult engine_app_load_startup_scene(EngineApp *app, int argc, char **argv)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const char *scene_argument = engine_bootstrap_get_arg_value(argc, argv, ENGINE_APP_FLAG_SCENE);
    if (scene_argument != NULL) {
        return load_scene(app, string_view_from_cstr(scene_argument));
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
        EngineResult status = load_scene(app, candidates[candidate_index]);
        if (status != ENGINE_RESULT_ERR_NOT_FOUND) {
            return status;
        }
    }
    return ENGINE_RESULT_OK;
}
