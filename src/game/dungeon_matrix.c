#include "game/dungeon_matrix.h"
#include <string.h>
#include "game/dungeon_tile.h"

EngineResult dungeon_matrix_init(
    DungeonMatrix *matrix,
    uint32_t default_tile)
{
    if (matrix == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    matrix->width = DUNGEON_GRID_WIDTH;
    matrix->height = DUNGEON_GRID_HEIGHT;
    return dungeon_matrix_clear(matrix, default_tile);
}

EngineResult dungeon_matrix_clear(
    DungeonMatrix *matrix,
    uint32_t fill_tile)
{
    if (matrix == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(matrix->cells, (int)fill_tile, sizeof(matrix->cells));
    return ENGINE_RESULT_OK;
}

bool dungeon_matrix_in_bounds(
    const DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y)
{
    if (matrix == NULL) {
        return false;
    }
    return (grid_x < matrix->width) && (grid_y < matrix->height);
}

EngineResult dungeon_matrix_get(
    const DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y,
    uint32_t *out_tile)
{
    if (matrix == NULL || out_tile == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dungeon_matrix_in_bounds(matrix, grid_x, grid_y)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    size_t cell_index = ((size_t)grid_y * (size_t)matrix->width) + (size_t)grid_x;
    *out_tile = (uint32_t)matrix->cells[cell_index];
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_matrix_set(
    DungeonMatrix *matrix,
    uint32_t grid_x,
    uint32_t grid_y,
    uint32_t tile_type)
{
    if (matrix == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dungeon_matrix_in_bounds(matrix, grid_x, grid_y)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    size_t cell_index = ((size_t)grid_y * (size_t)matrix->width) + (size_t)grid_x;
    matrix->cells[cell_index] = (uint8_t)tile_type;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_matrix_tile_to_world(
    uint32_t grid_x,
    uint32_t grid_y,
    float *out_world_x,
    float *out_world_y)
{
    if (out_world_x == NULL || out_world_y == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_world_x = ((float)grid_x * DUNGEON_TILE_SIZE_PIXELS) + DUNGEON_TILE_HALF_SIZE_PIXELS;
    *out_world_y = ((float)grid_y * DUNGEON_TILE_SIZE_PIXELS) + DUNGEON_TILE_HALF_SIZE_PIXELS;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_matrix_world_to_tile(
    float world_x,
    float world_y,
    uint32_t *out_grid_x,
    uint32_t *out_grid_y)
{
    if (out_grid_x == NULL || out_grid_y == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (world_x < DUNGEON_F32_ZERO || world_y < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    float raw_tile_x = world_x / DUNGEON_TILE_SIZE_PIXELS;
    float raw_tile_y = world_y / DUNGEON_TILE_SIZE_PIXELS;
    uint32_t computed_x = (uint32_t)raw_tile_x;
    uint32_t computed_y = (uint32_t)raw_tile_y;
    if (computed_x >= DUNGEON_GRID_WIDTH || computed_y >= DUNGEON_GRID_HEIGHT) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_grid_x = computed_x;
    *out_grid_y = computed_y;
    return ENGINE_RESULT_OK;
}

bool dungeon_matrix_is_solid_at_world(
    const DungeonMatrix *matrix,
    float world_x,
    float world_y)
{
    uint32_t tile_x = DUNGEON_U32_ZERO;
    uint32_t tile_y = DUNGEON_U32_ZERO;
    EngineResult result = dungeon_matrix_world_to_tile(world_x, world_y, &tile_x, &tile_y);
    if (result != ENGINE_RESULT_OK) {
        return true;
    }
    uint32_t tile_type = DUNGEON_TILE_WALL;
    result = dungeon_matrix_get(matrix, tile_x, tile_y, &tile_type);
    if (result != ENGINE_RESULT_OK) {
        return true;
    }
    return dungeon_tile_is_solid(tile_type);
}
