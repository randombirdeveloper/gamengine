#ifndef TESTS_GAME_TEST_FPS_GAME_MODULE_DEFS_H
#define TESTS_GAME_TEST_FPS_GAME_MODULE_DEFS_H

#include "core/core_defs.h"

#define TEST_FPS_MOD_SUITE_NAME          "game.fps_game_module"
#define TEST_CASE_FPS_MOD_LIFECYCLE      "lifecycle"
#define TEST_CASE_FPS_MOD_GUARDS         "bounds_guards"
#define TEST_CASE_FPS_MOD_OOM            "oom_sweep"

#define TEST_FPS_MOD_DELTA               0.0166667f
#define TEST_FPS_MOD_OOM_MAX_CALLS       16U

#endif