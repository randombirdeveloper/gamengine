#ifndef GAME_DUNGEON_MATRIX_H
#define GAME_DUNGEON_MATRIX_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_defs.h"

typedef struct DungeonMatrix {
    uint8_t cells[DUNGEON_GRID_WIDTH * DUNGEON_GRID_HEIGHT];
    uint32_t width;
    uint32_t height;
} DungeonMatrix;

ENGINE_NODISCARD EngineResult dungeon_matrix_init(
    DungeonMatrix *matrix,
    uint32_t default_tile);

ENGINE_NODISCARD EngineResult dungeon_matrix_clear(
    DungeonMatrix *matrix,
    uint32_t fill_tile);

ENGINE_NODISCARD bool dungeon_matrix_in_bounds(
    const DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y);

ENGINE_NODISCARD EngineResult dungeon_matrix_get(
    const DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y,
    uint32_t *out_tile);

ENGINE_NODISCARD EngineResult dungeon_matrix_set(
    DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y,
    uint32_t tile_type);

ENGINE_NODISCARD EngineResult dungeon_matrix_tile_to_world(
    uint32_t grid_x,
    uint32_t grid_y,
    float *out_world_x,
    float *out_world_y);

ENGINE_NODISCARD EngineResult dungeon_matrix_world_to_tile(
    float world_x,
    float world_y,
    uint32_t *out_grid_x,
    uint32_t *out_grid_y);

ENGINE_NODISCARD bool dungeon_matrix_is_solid_at_world(
    const DungeonMatrix *matrix,
    float world_x,
    float world_y);

#endif
