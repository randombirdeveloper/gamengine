#ifndef GAME_DUNGEON_GEN_H
#define GAME_DUNGEON_GEN_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_matrix.h"

typedef struct DungeonRoom {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t center_x;
    uint32_t center_y;
} DungeonRoom;

typedef struct DungeonGenConfig {
    uint64_t seed;
    uint64_t sequence;
    uint32_t room_attempts;
    uint32_t min_room_size;
    uint32_t max_room_size;
} DungeonGenConfig;

typedef struct DungeonGenResult {
    uint32_t room_count;
    uint32_t spawn_tile_x;
    uint32_t spawn_tile_y;
    uint32_t boss_tile_x;
    uint32_t boss_tile_y;
    uint32_t chest_count;
    DungeonRoom rooms[DUNGEON_GEN_MAX_ROOMS];
} DungeonGenResult;

DungeonGenConfig dungeon_gen_config_default(void);

ENGINE_NODISCARD EngineResult dungeon_gen_execute(
    DungeonMatrix *matrix,
    const DungeonGenConfig *config,
    DungeonGenResult *out_result);

#endif
