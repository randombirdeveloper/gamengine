#ifndef GAME_DUNGEON_GAME_MODULE_H
#define GAME_DUNGEON_GAME_MODULE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/game_module.h"
#include "input/input_manager.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"

typedef struct DungeonGameModule DungeonGameModule;
typedef struct DungeonGame DungeonGame;
typedef struct DungeonView DungeonView;
typedef struct DungeonRenderer DungeonRenderer;

ENGINE_NODISCARD EngineResult dungeon_game_module_create(
    Allocator *allocator,
    PlatformWindow *window,
    InputManager *input_mgr,
    uint64_t seed,
    DungeonGameModule **out_mod);

EngineResult dungeon_game_module_destroy(
    DungeonGameModule *mod);

ENGINE_NODISCARD EngineResult dungeon_game_module_get_desc(
    DungeonGameModule *mod,
    GameModuleDesc *out_desc);

void dungeon_game_module_handle_key_down(
    DungeonGameModule *mod,
    uint32_t scancode);

ENGINE_NODISCARD DungeonGame *dungeon_game_module_get_game(
    DungeonGameModule *mod);

ENGINE_NODISCARD DungeonView *dungeon_game_module_get_view(
    DungeonGameModule *mod);

ENGINE_NODISCARD DungeonRenderer *dungeon_game_module_get_renderer(
    DungeonGameModule *mod);

#endif
