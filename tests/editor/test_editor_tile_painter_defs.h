#ifndef TESTS_EDITOR_TEST_EDITOR_TILE_PAINTER_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_TILE_PAINTER_DEFS_H

#include <stdint.h>

#define TEST_TILE_PAINTER_SUITE_NAME "editor.tile_painter"
#define TEST_CASE_TILE_INIT "editor_tile_painter_init_and_modes"
#define TEST_CASE_TILE_PAINT "editor_tile_painter_brush_erase_fill"
#define TEST_CASE_TILE_WORLD "editor_tile_painter_world_coordinates"
#define TEST_CASE_TILE_INVALID "editor_tile_painter_invalid_arguments"

#define TEST_GRID_W 16U
#define TEST_GRID_H 16U

#define TEST_PAINT_X 4U
#define TEST_PAINT_Y 5U
#define TEST_WORLD_X 64.0f
#define TEST_WORLD_Y 96.0f
#define TEST_CELL_SIZE 32.0f
#define TEST_EXPECTED_GX 2U
#define TEST_EXPECTED_GY 3U

#endif
