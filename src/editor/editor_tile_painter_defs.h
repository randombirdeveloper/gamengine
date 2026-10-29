#ifndef EDITOR_EDITOR_TILE_PAINTER_DEFS_H
#define EDITOR_EDITOR_TILE_PAINTER_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TILE_GRID_MAX_WIDTH 64U
#define TILE_GRID_MAX_HEIGHT 64U
#define TILE_GRID_MAX_CELLS (64U * 64U)
#define TILE_DEFAULT_CELL_SIZE 32.0f

#define TILE_TYPE_EMPTY ((uint8_t)0U)
#define TILE_TYPE_FLOOR ((uint8_t)1U)
#define TILE_TYPE_WALL ((uint8_t)2U)
#define TILE_TYPE_WATER ((uint8_t)3U)
#define TILE_TYPE_LAVA ((uint8_t)4U)
#define TILE_TYPE_TRAP ((uint8_t)5U)
#define TILE_TYPE_DOOR ((uint8_t)6U)
#define TILE_TOTAL_TYPES ((uint8_t)7U)

#define TILE_ZERO_SZ ((size_t)0U)
#define TILE_ONE_SZ ((size_t)1U)
#define TILE_ZERO_U32 ((uint32_t)0U)
#define TILE_ONE_U32 ((uint32_t)1U)
#define TILE_ZERO_F32 0.0f

typedef enum TilePainterTool {
    TILE_TOOL_BRUSH = 0,
    TILE_TOOL_ERASE = 1,
    TILE_TOOL_FILL = 2
} TilePainterTool;

#endif
