#include "game/game_registry.h"
#include "game/fps_game_interpolation.h"
#include "game/fps_gpu_snapshot.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/dungeon_game_module.h"
#include "game/dungeon_game_module_defs.h"
#include "game/dungeon_scene_bridge.h"
#include "game/fps_defs.h"
#include "game/fps_game_module.h"
#include "game/game_registry_defs.h"
#include "memory/memory_defs.h"

struct GameRegistry {
    GameRegistryContext ctx;
    GameModuleRegistry *module_reg;
    DungeonGameModule *dungeon_mod;
    FpsGameModule *fps_mod;
    bool is_dungeon_active;
};

bool game_registry_wants_mouse_capture(const GameRegistry *registry)
{
    if (registry == NULL || registry->is_dungeon_active || registry->fps_mod == NULL) { return false; }
    const FpsGame *game = fps_game_module_get_game(registry->fps_mod);
    return game != NULL && !game->is_paused && !game->is_game_over && !game->is_victory;
}

void game_registry_set_focus(GameRegistry *registry, bool has_focus)
{
    if (registry != NULL && !has_focus && !registry->is_dungeon_active && registry->fps_mod != NULL) {
        FpsGame *game = fps_game_module_get_game(registry->fps_mod);
        if (game != NULL) { game->is_paused = true; }
    }
}

EngineResult game_registry_create(
    const GameRegistryContext *ctx,
    GameModuleRegistry *module_reg,
    GameRegistry **out_registry)
{
    if (ctx == NULL || ctx->allocator == NULL || module_reg == NULL || out_registry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_registry = NULL;
    GameRegistry *reg = NULL;
    EngineResult res = allocator_alloc_zeroed(ctx->allocator, sizeof(GameRegistry), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&reg);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    reg->ctx = *ctx;
    reg->module_reg = module_reg;
    reg->is_dungeon_active = true;

    engine_result_ignore(game_module_registry_init(module_reg));

    uint64_t seed = (ctx->seed != U64_ZERO) ? ctx->seed : GAME_REGISTRY_DEFAULT_SEED;
    res = dungeon_game_module_create(ctx->allocator, ctx->window, ctx->input_mgr, seed, &reg->dungeon_mod);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(ctx->allocator, reg, sizeof(GameRegistry)));
        return res;
    }
    GameModuleDesc d_desc = {0};
    engine_result_ignore(dungeon_game_module_get_desc(reg->dungeon_mod, &d_desc));
    engine_result_ignore(game_module_register(module_reg, &d_desc));

    res = fps_game_module_create(ctx->allocator, ctx->window, ctx->input_mgr, &reg->fps_mod);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(dungeon_game_module_destroy(reg->dungeon_mod));
        engine_result_ignore(allocator_free(ctx->allocator, reg, sizeof(GameRegistry)));
        return res;
    }
    if (reg->fps_mod != NULL) {
        fps_game_module_set_i18n(reg->fps_mod, ctx->i18n);
        fps_game_module_set_ecs(reg->fps_mod, ctx->ecs);
        engine_result_ignore(fps_game_module_set_audio(reg->fps_mod, ctx->audio_engine, ctx->vfs));
    }
    GameModuleDesc f_desc = {0};
    engine_result_ignore(fps_game_module_get_desc(reg->fps_mod, &f_desc));
    engine_result_ignore(game_module_register(module_reg, &f_desc));

    engine_result_ignore(game_module_set_active(module_reg, DUNGEON_MODULE_NAME));
    *out_registry = reg;
    return ENGINE_RESULT_OK;
}

EngineResult game_registry_destroy(GameRegistry *registry)
{
    if (registry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = registry->ctx.allocator;
    if (registry->module_reg != NULL) {
        game_module_shutdown_active(registry->module_reg);
    }
    if (registry->fps_mod != NULL) {
        engine_result_ignore(fps_game_module_destroy(registry->fps_mod));
        registry->fps_mod = NULL;
    }
    if (registry->dungeon_mod != NULL) {
        engine_result_ignore(dungeon_game_module_destroy(registry->dungeon_mod));
        registry->dungeon_mod = NULL;
    }
    return allocator_free(allocator, registry, sizeof(GameRegistry));
}

EngineResult game_registry_load_scene(
    GameRegistry *registry,
    StringView scene_uri,
    bool *out_is_dungeon)
{
    if (registry == NULL || registry->ctx.vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    DungeonGame *d_game = (registry->dungeon_mod != NULL) ? dungeon_game_module_get_game(registry->dungeon_mod) : NULL;
    EngineResult res = dungeon_scene_bridge_load_ecs_vfs(
        registry->ctx.ecs,
        registry->ctx.transform_type,
        registry->ctx.sprite_type,
        d_game,
        registry->ctx.vfs,
        scene_uri,
        registry->ctx.allocator,
        &registry->is_dungeon_active);

    if (res == ENGINE_RESULT_OK) {
        if (!registry->is_dungeon_active && registry->fps_mod != NULL) {
            engine_result_ignore(game_module_set_active(registry->module_reg, FPS_MODULE_NAME));
        } else {
            engine_result_ignore(game_module_set_active(registry->module_reg, DUNGEON_MODULE_NAME));
        }
        res = game_module_init_active(registry->module_reg);
        if (res == ENGINE_RESULT_OK && !registry->is_dungeon_active && registry->fps_mod != NULL && registry->ctx.ecs != NULL) {
            uint8_t *buf = NULL;
            size_t sz = SIZE_ZERO;
            if (vfs_context_read_entire_file(registry->ctx.vfs, scene_uri, registry->ctx.allocator, &buf, &sz) == ENGINE_RESULT_OK && buf != NULL) {
                res = fps_game_module_bind_scene_json(registry->fps_mod, (const char *)buf, sz);
                engine_result_ignore(allocator_free(registry->ctx.allocator, buf, sz));
            }
        }
    }
    if (out_is_dungeon != NULL) {
        *out_is_dungeon = registry->is_dungeon_active;
    }
    return res;
}

void game_registry_handle_key_down(
    GameRegistry *registry,
    uint32_t scancode)
{
    if (registry == NULL) {
        return;
    }
    if (registry->is_dungeon_active && registry->dungeon_mod != NULL) {
        dungeon_game_module_handle_key_down(registry->dungeon_mod, scancode);
    } else if (!registry->is_dungeon_active && registry->fps_mod != NULL) {
        fps_game_module_handle_key_down(registry->fps_mod, scancode);
    }
}

void game_registry_set_render_alpha(GameRegistry *registry, float alpha)
{
    if (registry != NULL && registry->fps_mod != NULL) { fps_game_module_set_render_alpha(registry->fps_mod, alpha); }
}

void game_registry_set_frame_clock(GameRegistry *registry, uint64_t frame_id, float frame_delta_time)
{
    if (registry != NULL && registry->fps_mod != NULL) {
        fps_game_module_set_frame_clock(registry->fps_mod, frame_id, frame_delta_time);
    }
}

EngineResult game_registry_save_snapshot(GameRegistry *registry, StringView uri, uint32_t variant)
{
    if (registry == NULL || registry->is_dungeon_active) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return fps_game_module_save_snapshot(registry->fps_mod, uri, variant);
}
