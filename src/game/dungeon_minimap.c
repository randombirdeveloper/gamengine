#include "game/dungeon_minimap.h"
#include <string.h>

EngineResult dungeon_minimap_init(
    DungeonMinimap *minimap,
    float screen_x,
    float screen_y,
    float size_pixels)
{
    if (minimap == NULL || size_pixels <= DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(minimap->explored, (int)DUNGEON_U32_ZERO, sizeof(minimap->explored));
    minimap->screen_x = screen_x;
    minimap->screen_y = screen_y;
    minimap->size_pixels = size_pixels;
    minimap->cell_size_pixels = size_pixels / (float)DUNGEON_GRID_WIDTH;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_minimap_reveal_around(
    DungeonMinimap *minimap,
    uint32_t tile_x,
    uint32_t tile_y,
    uint32_t radius)
{
    if (minimap == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t min_col = (tile_x > radius) ? (tile_x - radius) : DUNGEON_U32_ZERO;
    uint32_t max_col = (tile_x + radius < DUNGEON_GRID_WIDTH) ? (tile_x + radius) : (DUNGEON_GRID_WIDTH - DUNGEON_U32_ONE);
    uint32_t min_row = (tile_y > radius) ? (tile_y - radius) : DUNGEON_U32_ZERO;
    uint32_t max_row = (tile_y + radius < DUNGEON_GRID_HEIGHT) ? (tile_y + radius) : (DUNGEON_GRID_HEIGHT - DUNGEON_U32_ONE);

    for (uint32_t row = min_row; row <= max_row; row += DUNGEON_U32_ONE) {
        for (uint32_t col = min_col; col <= max_col; col += DUNGEON_U32_ONE) {
            size_t cell_index = ((size_t)row * (size_t)DUNGEON_GRID_WIDTH) + (size_t)col;
            if (cell_index < DUNGEON_GRID_CELL_COUNT) {
                minimap->explored[cell_index] = true;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

bool dungeon_minimap_is_explored(
    const DungeonMinimap *minimap,
    uint32_t tile_x,
    uint32_t tile_y)
{
    if (minimap == NULL || tile_x >= DUNGEON_GRID_WIDTH || tile_y >= DUNGEON_GRID_HEIGHT) {
        return false;
    }
    size_t cell_index = ((size_t)tile_y * (size_t)DUNGEON_GRID_WIDTH) + (size_t)tile_x;
    return minimap->explored[cell_index];
}

EngineResult dungeon_minimap_world_to_screen(
    const DungeonMinimap *minimap,
    float world_x,
    float world_y,
    Vec2 *out_screen_position)
{
    if (minimap == NULL || out_screen_position == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float normalized_x = world_x / (float)(DUNGEON_GRID_WIDTH * (uint32_t)DUNGEON_TILE_SIZE_PIXELS);
    float normalized_y = world_y / (float)(DUNGEON_GRID_HEIGHT * (uint32_t)DUNGEON_TILE_SIZE_PIXELS);

    if (normalized_x < DUNGEON_F32_ZERO) {
        normalized_x = DUNGEON_F32_ZERO;
    }
    if (normalized_y < DUNGEON_F32_ZERO) {
        normalized_y = DUNGEON_F32_ZERO;
    }
    out_screen_position->x = minimap->screen_x + (normalized_x * minimap->size_pixels);
    out_screen_position->y = minimap->screen_y + (normalized_y * minimap->size_pixels);
    return ENGINE_RESULT_OK;
}
