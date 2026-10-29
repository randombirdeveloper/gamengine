#ifndef GAME_DUNGEON_COMBAT_H
#define GAME_DUNGEON_COMBAT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_combat_defs.h"
#include "game/dungeon_game.h"

ENGINE_NODISCARD EngineResult dungeon_combat_apply_player_attack(
    DungeonGame *game);

ENGINE_NODISCARD EngineResult dungeon_combat_apply_player_shoot(
    DungeonGame *game);

ENGINE_NODISCARD EngineResult dungeon_combat_update(
    DungeonGame *game,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_combat_handle_input(
    DungeonGame *game,
    const InputDeviceState *input_state);

#endif
