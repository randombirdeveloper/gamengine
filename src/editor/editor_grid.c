#include "editor/editor_grid.h"
#include <math.h>
#include <string.h>

EngineResult editor_grid_init(
    EditorGrid *grid,
    EditorMode mode)
{
    if (grid == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(grid, (int)EDITOR_U32_ZERO, sizeof(EditorGrid));
    grid->mode = mode;
    grid->cell_size = (mode == EDITOR_MODE_2D) ? EDITOR_GRID_DEFAULT_CELL_2D : EDITOR_GRID_DEFAULT_CELL_3D;
    grid->division_count = EDITOR_GRID_DEFAULT_DIVISIONS;
    grid->extent = EDITOR_GRID_DEFAULT_EXTENT_3D;
    grid->snap_enabled = false;
    grid->snap_step = EDITOR_GRID_SNAP_DEFAULT_STEP;
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_set_mode(
    EditorGrid *grid,
    EditorMode mode)
{
    if (grid == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->mode = mode;
    grid->cell_size = (mode == EDITOR_MODE_2D) ? EDITOR_GRID_DEFAULT_CELL_2D : EDITOR_GRID_DEFAULT_CELL_3D;
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_set_cell_size(
    EditorGrid *grid,
    float cell_size)
{
    if (grid == NULL || cell_size <= EDITOR_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->cell_size = cell_size;
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_set_extent(
    EditorGrid *grid,
    float extent)
{
    if (grid == NULL || extent <= EDITOR_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->extent = extent;
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_set_snap(
    EditorGrid *grid,
    bool enabled,
    float step)
{
    if (grid == NULL || (enabled && step <= EDITOR_F32_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    grid->snap_enabled = enabled;
    grid->snap_step = step;
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_snap_position(
    const EditorGrid *grid,
    Vec3 position,
    Vec3 *out_snapped)
{
    if (grid == NULL || out_snapped == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!grid->snap_enabled || grid->snap_step <= EDITOR_F32_ZERO) {
        *out_snapped = position;
        return ENGINE_RESULT_OK;
    }
    float step = grid->snap_step;
    float snap_x = roundf(position.x / step) * step;
    float snap_y = roundf(position.y / step) * step;
    float snap_z = (grid->mode == EDITOR_MODE_2D) ? EDITOR_F32_ZERO : roundf(position.z / step) * step;

    *out_snapped = vec3_create(snap_x, snap_y, snap_z);
    return ENGINE_RESULT_OK;
}

EngineResult editor_grid_get_line_count(
    const EditorGrid *grid,
    uint32_t *out_line_count)
{
    if (grid == NULL || out_line_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t lines_per_axis = (grid->division_count * EDITOR_U32_TWO) + EDITOR_U32_ONE;
    *out_line_count = lines_per_axis * EDITOR_U32_TWO;
    return ENGINE_RESULT_OK;
}
