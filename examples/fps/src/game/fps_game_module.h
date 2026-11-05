#ifndef GAME_FPS_GAME_MODULE_H
#define GAME_FPS_GAME_MODULE_H

#include "audio/audio_engine.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/game_module.h"
#include "ecs/ecs_world.h"
#include "game/fps_game.h"
#include "game/fps_game_module_defs.h"
#include "game/fps_view.h"
#include "input/input_manager.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"
#include "vfs/vfs_context.h"

typedef struct FpsGameModule FpsGameModule;
typedef struct I18nContext I18nContext;
void fps_game_module_set_i18n(FpsGameModule *mod, I18nContext *i18n);
void fps_game_module_set_ecs(FpsGameModule *mod, EcsWorld *ecs);
ENGINE_NODISCARD EngineResult fps_game_module_bind_scene_json(
    FpsGameModule *mod,
    const char *json_text,
    size_t text_length);
ENGINE_NODISCARD EngineResult fps_game_module_set_weapon_settings(FpsGameModule *module, const FpsWeaponSettings *settings);

ENGINE_NODISCARD EngineResult fps_game_module_set_audio(
    FpsGameModule *mod,
    AudioEngine *audio_engine,
    VfsContext *vfs);

ENGINE_NODISCARD EngineResult fps_game_module_create(
    Allocator *allocator,
    PlatformWindow *window,
    InputManager *input_mgr,
    FpsGameModule **out_mod);

EngineResult fps_game_module_destroy(
    FpsGameModule *mod);

ENGINE_NODISCARD EngineResult fps_game_module_get_desc(
    FpsGameModule *mod,
    GameModuleDesc *out_desc);

ENGINE_NODISCARD FpsGame *fps_game_module_get_game(
    FpsGameModule *mod);

ENGINE_NODISCARD FpsView *fps_game_module_get_view(
    FpsGameModule *mod);

void fps_game_module_handle_key_down(
    FpsGameModule *mod,
    uint32_t scancode);

#endif
