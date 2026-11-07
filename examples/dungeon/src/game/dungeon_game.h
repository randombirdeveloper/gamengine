#ifndef GAME_DUNGEON_GAME_H
#define GAME_DUNGEON_GAME_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_armor.h"
#include "game/dungeon_bow.h"
#include "game/dungeon_chest.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_enemy.h"
#include "game/dungeon_floor.h"
#include "game/dungeon_gen.h"
#include "game/dungeon_inventory.h"
#include "game/dungeon_loot.h"
#include "game/dungeon_matrix.h"
#include "game/dungeon_menu.h"
#include "game/dungeon_minimap.h"
#include "game/dungeon_particles.h"
#include "game/dungeon_player.h"
#include "game/dungeon_projectile.h"
#include "game/dungeon_save.h"
#include "game/dungeon_shake.h"
#include "game/dungeon_text.h"
#include "game/dungeon_trap.h"
#include "game/dungeon_wall.h"
#include "input/input_device_state.h"
#include "memory/allocator.h"

typedef struct DungeonGame {
    Allocator *allocator;
    DungeonMatrix matrix;
    DungeonGenResult gen_result;
    DungeonPlayer player;
    DungeonInventory inventory;
    DungeonArmor armor;
    DungeonBow bow;
    DungeonChestSystem chests;
    DungeonLootSystem loot;
    DungeonWallSystem walls;
    DungeonSaveData last_save;
    uint8_t save_buffer[sizeof(DungeonSaveData)];
    DungeonEnemyPool enemies;
    DungeonMinimap minimap;
    DungeonMenu *menu;
    DungeonShake shake;
    DungeonParticlePool particles;
    DungeonFloatingTextPool texts;
    DungeonProjectilePool projectiles;
    DungeonTrapPool traps;
    DungeonFloor floor;
    uint32_t state;
    uint64_t playthrough_seed;
    float victory_timer;
} DungeonGame;

ENGINE_NODISCARD EngineResult dungeon_game_create(
    Allocator *allocator,
    uint64_t seed,
    DungeonGame **out_game);

ENGINE_NODISCARD EngineResult dungeon_game_destroy(
    DungeonGame *game);

ENGINE_NODISCARD EngineResult dungeon_game_restart(
    DungeonGame *game,
    uint64_t new_seed);

ENGINE_NODISCARD EngineResult dungeon_game_handle_input(
    DungeonGame *game,
    const InputDeviceState *input_state);

ENGINE_NODISCARD EngineResult dungeon_game_update(
    DungeonGame *game,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_game_interact(
    DungeonGame *game);

ENGINE_NODISCARD uint32_t dungeon_game_get_state(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonPlayer *dungeon_game_get_player(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonMatrix *dungeon_game_get_matrix(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonEnemyPool *dungeon_game_get_enemies(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonMinimap *dungeon_game_get_minimap(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonInventory *dungeon_game_get_inventory(
    const DungeonGame *game);

ENGINE_NODISCARD DungeonMenu *dungeon_game_get_menu(
    DungeonGame *game);

ENGINE_NODISCARD const DungeonMenu *dungeon_game_get_menu_const(
    const DungeonGame *game);

ENGINE_NODISCARD bool dungeon_game_is_paused(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonFloor *dungeon_game_get_floor(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonShake *dungeon_game_get_shake(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonParticlePool *dungeon_game_get_particles(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonFloatingTextPool *dungeon_game_get_texts(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonProjectilePool *dungeon_game_get_projectiles(
    const DungeonGame *game);

ENGINE_NODISCARD const DungeonTrapPool *dungeon_game_get_traps(
    const DungeonGame *game);

#endif
