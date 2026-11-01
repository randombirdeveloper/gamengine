#ifndef TESTS_RENDERER_SW3D_TEST_SW3D_DEFS_H
#define TESTS_RENDERER_SW3D_TEST_SW3D_DEFS_H

#include <stdint.h>

#define TEST_SW3D_WIDTH ((uint32_t)64U)
#define TEST_SW3D_HEIGHT ((uint32_t)64U)
#define TEST_SW3D_NEAR_Z (1.0f)
#define TEST_SW3D_Z_FRONT (5.0f)
#define TEST_SW3D_Z_BEHIND (-2.0f)
#define TEST_SW3D_FOV (60.0f)
#define TEST_SW3D_ZERO (0.0f)
#define TEST_SW3D_COLOR_RED ((uint32_t)0xFFFF0000U)
#define TEST_SW3D_COLOR_BLUE ((uint32_t)0xFF0000FFU)
#define TEST_SW3D_COLOR_GREEN ((uint32_t)0xFF00FF00U)
#define TEST_SW3D_COUNT_ZERO ((uint32_t)0U)
#define TEST_SW3D_COUNT_ONE ((uint32_t)1U)
#define TEST_SW3D_COUNT_TWO ((uint32_t)2U)
#define TEST_SW3D_INIT_COUNT ((uint32_t)99U)
#define TEST_SW3D_HALF (0.5f)
#define TEST_SW3D_BLIT_DIM ((uint32_t)2U)
#define TEST_SW3D_CENTER_Y ((uint32_t)25U)
#define TEST_SW3D_CENTER_X ((uint32_t)32U)
#define TEST_SW3D_DEPTH_MIN_THRESH (0.4f)
#define TEST_SW3D_CAM_Y (2.0f)
#define TEST_SW3D_CAM_Z (-6.0f)
#define TEST_SW3D_BOX_Y (1.0f)
#define TEST_SW3D_BOX_SIZE (2.0f)
#define TEST_SW3D_SHADOW_RAD (1.5f)
#define TEST_SW3D_LIGHT_X (1.0f)
#define TEST_SW3D_LIGHT_Y (2.0f)
#define TEST_SW3D_LIGHT_Z (-1.0f)

#define TEST_SW3D_CLIP_SUITE_NAME "renderer.sw3d_clip"
#define TEST_SW3D_TARGET_SUITE_NAME "renderer.sw3d_target"
#define TEST_SW3D_RASTER_SUITE_NAME "renderer.sw3d_raster"

#define TEST_CASE_SW3D_CLIP_ALL_IN "sw3d_clip_all_in"
#define TEST_CASE_SW3D_CLIP_ALL_OUT "sw3d_clip_all_out"
#define TEST_CASE_SW3D_CLIP_ONE_IN "sw3d_clip_one_in"
#define TEST_CASE_SW3D_CLIP_TWO_IN "sw3d_clip_two_in"
#define TEST_CASE_SW3D_TARGET_LIFECYCLE "sw3d_target_lifecycle"
#define TEST_CASE_SW3D_TARGET_CLEAR "sw3d_target_clear"
#define TEST_CASE_SW3D_RASTER_TRIANGLE "sw3d_raster_triangle"
#define TEST_CASE_SW3D_RASTER_BOX "sw3d_raster_box"

#endif
