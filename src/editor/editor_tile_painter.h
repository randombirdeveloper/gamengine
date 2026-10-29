#ifndef EDITOR_EDITOR_TILE_PAINTER_H
#define EDITOR_EDITOR_TILE_PAINTER_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_tile_painter_defs.h"

typedef struct EditorTilePainter {
    uint8_t cells[TILE_GRID_MAX_CELLS];
    uint32_t width;
    uint32_t height;
    uint8_t active_tile;
    TilePainterTool active_tool;
    uint32_t painted_count;
} EditorTilePainter;

ENGINE_NODISCARD EngineResult editor_tile_painter_init(
    EditorTilePainter *painter,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD EngineResult editor_tile_painter_set_active_tile(
    EditorTilePainter *painter,
    uint8_t tile_type);

ENGINE_NODISCARD EngineResult editor_tile_painter_set_tool(
    EditorTilePainter *painter,
    TilePainterTool tool);

ENGINE_NODISCARD EngineResult editor_tile_painter_paint_at(
    EditorTilePainter *painter,
    uint32_t gx,
    uint32_t gy);

ENGINE_NODISCARD EngineResult editor_tile_painter_get_tile(
    const EditorTilePainter *painter,
    uint32_t gx,
    uint32_t gy,
    uint8_t *out_tile);

ENGINE_NODISCARD EngineResult editor_tile_painter_clear(
    EditorTilePainter *painter,
    uint8_t default_tile);

ENGINE_NODISCARD EngineResult editor_tile_painter_world_to_grid(
    float world_x,
    float world_y,
    float cell_size,
    uint32_t *out_gx,
    uint32_t *out_gy);

#endif
