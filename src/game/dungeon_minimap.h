#ifndef GAME_DUNGEON_MINIMAP_H
#define GAME_DUNGEON_MINIMAP_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_defs.h"
#include "math/vec2.h"
#include "math/vec4.h"

typedef struct DungeonMinimapMarker {
    Vec2 screen_position;
    Vec4 color;
    float radius;
    bool is_boss;
} DungeonMinimapMarker;

typedef struct DungeonMinimap {
    bool explored[DUNGEON_GRID_CELL_COUNT];
    float screen_x;
    float screen_y;
    float size_pixels;
    float cell_size_pixels;
} DungeonMinimap;

ENGINE_NODISCARD EngineResult dungeon_minimap_init(
    DungeonMinimap *minimap,
    float screen_x,
    float screen_y,
    float size_pixels);

ENGINE_NODISCARD EngineResult dungeon_minimap_reveal_around(
    DungeonMinimap *minimap,
    uint32_t tile_x,
    uint32_t tile_y,
    uint32_t radius);

ENGINE_NODISCARD bool dungeon_minimap_is_explored(
    const DungeonMinimap *minimap,
    uint32_t tile_x,
    uint32_t tile_y);

ENGINE_NODISCARD EngineResult dungeon_minimap_world_to_screen(
    const DungeonMinimap *minimap,
    float world_x,
    float world_y,
    Vec2 *out_screen_position);

#endif
