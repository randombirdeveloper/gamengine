#ifndef GAME_DUNGEON_GAME_MODULE_ENTRY_H
#define GAME_DUNGEON_GAME_MODULE_ENTRY_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/game_module_api_types.h"
#include "core/game_module_loader_defs.h"
#include "game/dungeon_game_module_entry_defs.h"

ENGINE_MODULE_EXPORT ENGINE_NODISCARD EngineResult dungeon_game_module_query(
    const EngineGameModuleQuery *query,
    EngineGameModuleApi *out_api);

#if defined(ENGINE_BUILD_DYNAMIC_GAME_MODULE)
ENGINE_MODULE_EXPORT ENGINE_NODISCARD EngineResult engine_game_module_query(
    const EngineGameModuleQuery *query,
    EngineGameModuleApi *out_api);
#endif

#endif
