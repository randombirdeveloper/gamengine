#ifndef GAME_GAME_REGISTRY_H
#define GAME_GAME_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>
#include "audio/audio_engine.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/game_module.h"
#include "core/string_view.h"
#include "ecs/ecs_world.h"
#include "input/input_manager.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"
#include "vfs/vfs_context.h"

typedef struct GameRegistryContext {
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    EcsWorld *ecs;
    ComponentTypeId transform_type;
    ComponentTypeId sprite_type;
    VfsContext *vfs;
    uint64_t seed;
    bool is_headless;
    AudioEngine *audio_engine;
    I18nContext *i18n;
} GameRegistryContext;

typedef struct GameRegistry GameRegistry;

ENGINE_NODISCARD EngineResult game_registry_create(
    const GameRegistryContext *ctx,
    GameModuleRegistry *module_reg,
    GameRegistry **out_registry);

EngineResult game_registry_destroy(
    GameRegistry *registry);

ENGINE_NODISCARD EngineResult game_registry_load_scene(
    GameRegistry *registry,
    StringView scene_uri,
    bool *out_is_dungeon);

void game_registry_handle_key_down(
    GameRegistry *registry,
    uint32_t scancode);
bool game_registry_wants_mouse_capture(const GameRegistry *registry);
void game_registry_set_focus(GameRegistry *registry, bool has_focus);

void game_registry_set_render_alpha(GameRegistry *registry, float alpha);
void game_registry_set_frame_clock(GameRegistry *registry, uint64_t frame_id, float frame_delta_time);
ENGINE_NODISCARD EngineResult game_registry_save_snapshot(GameRegistry *registry, StringView uri, uint32_t variant);

#endif
