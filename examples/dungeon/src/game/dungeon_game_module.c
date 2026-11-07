#include "game/dungeon_game_module.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/dungeon_game.h"
#include "game/dungeon_game_module_defs.h"
#include "game/dungeon_menu.h"
#include "game/dungeon_renderer.h"
#include "game/dungeon_view.h"
#include "game/dungeon_view_defs.h"
#include "memory/memory_defs.h"

struct DungeonGameModule {
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    DungeonGame *game;
    DungeonView *view;
    DungeonRenderer renderer;
    uint64_t seed;
    bool is_initialized;
};

static EngineResult dungeon_mod_init_cb(void *user_data)
{
    DungeonGameModule *mod = (DungeonGameModule *)user_data;
    if (mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (mod->game == NULL) {
        EngineResult r = dungeon_game_create(mod->allocator, mod->seed, &mod->game);
        if (r != ENGINE_RESULT_OK) {
            return r;
        }
    }
    if (mod->view == NULL) {
        EngineResult r = dungeon_view_create(mod->allocator, DUNGEON_VIEW_WIDTH, DUNGEON_VIEW_HEIGHT, &mod->view);
        if (r != ENGINE_RESULT_OK) {
            engine_result_ignore(dungeon_game_destroy(mod->game));
            mod->game = NULL;
            return r;
        }
    }
    engine_result_ignore(dungeon_renderer_init(&mod->renderer, mod->allocator));
    mod->is_initialized = true;
    return ENGINE_RESULT_OK;
}

static EngineResult dungeon_mod_update_cb(void *user_data, float delta_time)
{
    DungeonGameModule *mod = (DungeonGameModule *)user_data;
    if (mod == NULL || mod->game == NULL) {
        return ENGINE_RESULT_OK;
    }
    const InputDeviceState *inp = (mod->input_mgr != NULL) ? input_manager_device_state(mod->input_mgr) : NULL;
    if (inp != NULL) {
        engine_result_ignore(dungeon_game_handle_input(mod->game, inp));
    }
    return dungeon_game_update(mod->game, delta_time);
}

static EngineResult dungeon_mod_render_cb(void *user_data)
{
    DungeonGameModule *mod = (DungeonGameModule *)user_data;
    if (mod == NULL || mod->game == NULL || mod->view == NULL) {
        return ENGINE_RESULT_OK;
    }
    Debug2DPass dummy_pass = {0};
    engine_result_ignore(dungeon_renderer_draw(&mod->renderer, mod->game, &dummy_pass, (float)DUNGEON_MODULE_FIXED_DT));
    return dungeon_view_render(mod->view, mod->game, mod->window, (float)DUNGEON_MODULE_FIXED_DT);
}

static void dungeon_mod_shutdown_cb(void *user_data)
{
    DungeonGameModule *mod = (DungeonGameModule *)user_data;
    if (mod == NULL) {
        return;
    }
    engine_result_ignore(dungeon_renderer_cleanup(&mod->renderer));
    if (mod->view != NULL) {
        engine_result_ignore(dungeon_view_destroy(mod->view));
        mod->view = NULL;
    }
    if (mod->game != NULL) {
        engine_result_ignore(dungeon_game_destroy(mod->game));
        mod->game = NULL;
    }
    mod->is_initialized = false;
}

EngineResult dungeon_game_module_create(
    Allocator *allocator,
    PlatformWindow *window,
    InputManager *input_mgr,
    uint64_t seed,
    DungeonGameModule **out_mod)
{
    if (allocator == NULL || out_mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mod = NULL;
    DungeonGameModule *mod = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(DungeonGameModule), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mod);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    mod->allocator = allocator;
    mod->window = window;
    mod->input_mgr = input_mgr;
    mod->seed = seed;
    *out_mod = mod;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_game_module_destroy(DungeonGameModule *mod)
{
    if (mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = mod->allocator;
    dungeon_mod_shutdown_cb(mod);
    return allocator_free(allocator, mod, sizeof(DungeonGameModule));
}

EngineResult dungeon_game_module_get_desc(
    DungeonGameModule *mod,
    GameModuleDesc *out_desc)
{
    if (mod == NULL || out_desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_desc->module_name = DUNGEON_MODULE_NAME;
    out_desc->version_major = DUNGEON_MODULE_VERSION_MAJOR;
    out_desc->version_minor = DUNGEON_MODULE_VERSION_MINOR;
    out_desc->user_data = mod;
    out_desc->vtable.init = dungeon_mod_init_cb;
    out_desc->vtable.update = dungeon_mod_update_cb;
    out_desc->vtable.render = dungeon_mod_render_cb;
    out_desc->vtable.shutdown = dungeon_mod_shutdown_cb;
    return ENGINE_RESULT_OK;
}

void dungeon_game_module_handle_key_down(
    DungeonGameModule *mod,
    uint32_t scancode)
{
    if (mod != NULL && mod->game != NULL) {
        dungeon_menu_handle_key_down(dungeon_game_get_menu(mod->game), scancode);
    }
}

DungeonGame *dungeon_game_module_get_game(DungeonGameModule *mod)
{
    return (mod != NULL) ? mod->game : NULL;
}

DungeonView *dungeon_game_module_get_view(DungeonGameModule *mod)
{
    return (mod != NULL) ? mod->view : NULL;
}

DungeonRenderer *dungeon_game_module_get_renderer(DungeonGameModule *mod)
{
    return (mod != NULL) ? &mod->renderer : NULL;
}
