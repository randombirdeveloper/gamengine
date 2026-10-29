#ifndef EDITOR_EDITOR_GRID_H
#define EDITOR_EDITOR_GRID_H

#include "editor/editor_defs.h"
#include "math/vec3.h"

typedef struct EditorGrid {
    EditorMode mode;
    float cell_size;
    uint32_t division_count;
    float extent;
    bool snap_enabled;
    float snap_step;
} EditorGrid;

ENGINE_NODISCARD EngineResult editor_grid_init(
    EditorGrid *grid,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_grid_set_mode(
    EditorGrid *grid,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_grid_set_cell_size(
    EditorGrid *grid,
    float cell_size);

ENGINE_NODISCARD EngineResult editor_grid_set_extent(
    EditorGrid *grid,
    float extent);

ENGINE_NODISCARD EngineResult editor_grid_set_snap(
    EditorGrid *grid,
    bool enabled,
    float step);

ENGINE_NODISCARD EngineResult editor_grid_snap_position(
    const EditorGrid *grid,
    Vec3 position,
    Vec3 *out_snapped);

ENGINE_NODISCARD EngineResult editor_grid_get_line_count(
    const EditorGrid *grid,
    uint32_t *out_line_count);

#endif
