#include "editor/editor_tile_painter.h"
#include <string.h>

EngineResult editor_tile_painter_init(
    EditorTilePainter *painter,
    uint32_t width,
    uint32_t height)
{
    if (painter == NULL || width == TILE_ZERO_U32 || height == TILE_ZERO_U32 ||
        width > TILE_GRID_MAX_WIDTH || height > TILE_GRID_MAX_HEIGHT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(painter, (int)TILE_ZERO_SZ, sizeof(EditorTilePainter));
    painter->width = width;
    painter->height = height;
    painter->active_tile = TILE_TYPE_FLOOR;
    painter->active_tool = TILE_TOOL_BRUSH;
    return ENGINE_RESULT_OK;
}

EngineResult editor_tile_painter_set_active_tile(
    EditorTilePainter *painter,
    uint8_t tile_type)
{
    if (painter == NULL || tile_type >= TILE_TOTAL_TYPES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    painter->active_tile = tile_type;
    return ENGINE_RESULT_OK;
}

EngineResult editor_tile_painter_set_tool(
    EditorTilePainter *painter,
    TilePainterTool tool)
{
    if (painter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    painter->active_tool = tool;
    return ENGINE_RESULT_OK;
}

static void flood_fill(
    EditorTilePainter *painter,
    uint32_t gx,
    uint32_t gy,
    uint8_t target_tile,
    uint8_t replacement_tile)
{
    if (target_tile == replacement_tile) {
        return;
    }
    size_t stack_x[TILE_GRID_MAX_CELLS];
    size_t stack_y[TILE_GRID_MAX_CELLS];
    size_t top = TILE_ZERO_SZ;

    stack_x[top] = (size_t)gx;
    stack_y[top] = (size_t)gy;
    top += TILE_ONE_SZ;

    while (top > TILE_ZERO_SZ) {
        top -= TILE_ONE_SZ;
        size_t cx = stack_x[top];
        size_t cy = stack_y[top];
        size_t idx = cy * (size_t)painter->width + cx;

        if (painter->cells[idx] != target_tile) {
            continue;
        }
        painter->cells[idx] = replacement_tile;
        painter->painted_count += TILE_ONE_U32;

        if (cx > TILE_ZERO_SZ && top < TILE_GRID_MAX_CELLS) {
            stack_x[top] = cx - TILE_ONE_SZ;
            stack_y[top] = cy;
            top += TILE_ONE_SZ;
        }
        if (cx + TILE_ONE_SZ < (size_t)painter->width && top < TILE_GRID_MAX_CELLS) {
            stack_x[top] = cx + TILE_ONE_SZ;
            stack_y[top] = cy;
            top += TILE_ONE_SZ;
        }
        if (cy > TILE_ZERO_SZ && top < TILE_GRID_MAX_CELLS) {
            stack_x[top] = cx;
            stack_y[top] = cy - TILE_ONE_SZ;
            top += TILE_ONE_SZ;
        }
        if (cy + TILE_ONE_SZ < (size_t)painter->height && top < TILE_GRID_MAX_CELLS) {
            stack_x[top] = cx;
            stack_y[top] = cy + TILE_ONE_SZ;
            top += TILE_ONE_SZ;
        }
    }
}

EngineResult editor_tile_painter_paint_at(
    EditorTilePainter *painter,
    uint32_t gx,
    uint32_t gy)
{
    if (painter == NULL || gx >= painter->width || gy >= painter->height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = (size_t)gy * (size_t)painter->width + (size_t)gx;

    if (painter->active_tool == TILE_TOOL_BRUSH) {
        painter->cells[idx] = painter->active_tile;
        painter->painted_count += TILE_ONE_U32;
    } else if (painter->active_tool == TILE_TOOL_ERASE) {
        painter->cells[idx] = TILE_TYPE_EMPTY;
        painter->painted_count += TILE_ONE_U32;
    } else if (painter->active_tool == TILE_TOOL_FILL) {
        uint8_t target = painter->cells[idx];
        flood_fill(painter, gx, gy, target, painter->active_tile);
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_tile_painter_get_tile(
    const EditorTilePainter *painter,
    uint32_t gx,
    uint32_t gy,
    uint8_t *out_tile)
{
    if (painter == NULL || out_tile == NULL || gx >= painter->width || gy >= painter->height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = (size_t)gy * (size_t)painter->width + (size_t)gx;
    *out_tile = painter->cells[idx];
    return ENGINE_RESULT_OK;
}

EngineResult editor_tile_painter_clear(
    EditorTilePainter *painter,
    uint8_t default_tile)
{
    if (painter == NULL || default_tile >= TILE_TOTAL_TYPES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t total = (size_t)painter->width * (size_t)painter->height;
    memset(painter->cells, (int)default_tile, total);
    painter->painted_count = TILE_ZERO_U32;
    return ENGINE_RESULT_OK;
}

EngineResult editor_tile_painter_world_to_grid(
    float world_x,
    float world_y,
    float cell_size,
    uint32_t *out_gx,
    uint32_t *out_gy)
{
    if (out_gx == NULL || out_gy == NULL || cell_size <= TILE_ZERO_F32 ||
        world_x < TILE_ZERO_F32 || world_y < TILE_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_gx = (uint32_t)(world_x / cell_size);
    *out_gy = (uint32_t)(world_y / cell_size);
    return ENGINE_RESULT_OK;
}
