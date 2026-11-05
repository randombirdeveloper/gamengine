#ifndef TESTS_GAME_TEST_FPS_VIEW_RASTER_DEFS_H
#define TESTS_GAME_TEST_FPS_VIEW_RASTER_DEFS_H

#include "core/core_defs.h"

#define TEST_FPS_VIEW_RASTER_SUITE_NAME  "game.fps_view_raster"
#define TEST_CASE_RASTER_OPS             "raster_ops"
#define TEST_CASE_RASTER_GUARDS          "null_guards"

#define TEST_RASTER_TEST_DIM             64U
#define TEST_RASTER_TEST_PIXELS          4096U
#define TEST_RASTER_FOCAL                32.0f
#define TEST_RASTER_FOV                  65.0f
#define TEST_RASTER_P_Z                  5.0f
#define TEST_RASTER_SAMPLE_COLOR         0xFF475569U
#define TEST_RASTER_QUAD_MIN 8.0f
#define TEST_RASTER_QUAD_MAX 24.0f
#define TEST_RASTER_QUAD_CENTER 16U
#define TEST_RASTER_QUAD_CASE "projected_quad_depth_occlusion"

#endif
