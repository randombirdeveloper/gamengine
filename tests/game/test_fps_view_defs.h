#ifndef TESTS_GAME_TEST_FPS_VIEW_DEFS_H
#define TESTS_GAME_TEST_FPS_VIEW_DEFS_H

#include "core/core_defs.h"

#define TEST_FPS_VIEW_SUITE_NAME         "game.fps_view"
#define TEST_CASE_VIEW_LIFECYCLE         "lifecycle_render"
#define TEST_CASE_VIEW_GUARDS            "bounds_guards"
#define TEST_CASE_VIEW_RASTER_HUD        "raster_hud"
#define TEST_CASE_VIEW_OOM               "oom_sweep"

#define TEST_FPS_VIEW_WIDTH              320U
#define TEST_FPS_VIEW_HEIGHT             180U
#define TEST_FPS_VIEW_DELTA              0.0166667f
#define TEST_FPS_VIEW_OOM_MAX_CALLS      16U
#define TEST_FPS_VIEW_TEST_DIM           64U
#define TEST_FPS_VIEW_TEST_PIXELS        4096U
#define TEST_FPS_VIEW_FOCAL              32.0f
#define TEST_FPS_VIEW_FOV                65.0f
#define TEST_FPS_VIEW_SAMPLE_POS_Z       5.0f
#define TEST_FPS_VIEW_BOX_POS_Z          6.0f
#define TEST_FPS_VIEW_COLOR_SAMPLE       0xFF334155U
#define TEST_FPS_VIEW_ENEMY_HP           50U
#define TEST_FPS_VIEW_ENEMY_MAX_HP       100U

#endif