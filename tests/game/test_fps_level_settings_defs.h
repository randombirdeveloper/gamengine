#ifndef TEST_GAME_FPS_LEVEL_SETTINGS_DEFS_H
#define TEST_GAME_FPS_LEVEL_SETTINGS_DEFS_H
#include "game/test_fps_gpu_fixture_defs.h"

#define TEST_FPS_LEVEL_SUITE "fps_level_settings"
#define TEST_FPS_LEVEL_VALID "connected_doors_collision_and_restart"
#define TEST_FPS_LEVEL_OOM "missing_invalid_and_oom_rollback"
#define TEST_FPS_LEVEL_OOM_LIMIT 180U
#define TEST_FPS_LEVEL_INVALID "[fps.level]\nroom0 = (999.0, 0.0, 0.0)\n"
#define TEST_FPS_LEVEL_TARGET_HEALTH 500U
#define TEST_FPS_LEVEL_SENTINEL_HEALTH 777U
#define TEST_FPS_LEVEL_MISSING_HEALTH TEST_GPU_LEVEL_BASE TEST_GPU_NAV_SETTINGS
#define TEST_FPS_LEVEL_ZERO_HEALTH TEST_GPU_LEVEL_BASE TEST_GPU_NAV_SETTINGS "[fps.training_target]\nhealth = 0\n"
#define TEST_FPS_LEVEL_NEGATIVE_HEALTH TEST_GPU_LEVEL_BASE TEST_GPU_NAV_SETTINGS "[fps.training_target]\nhealth = -5\n"
#define TEST_FPS_LEVEL_EXCESSIVE_HEALTH TEST_GPU_LEVEL_BASE TEST_GPU_NAV_SETTINGS "[fps.training_target]\nhealth = 2000000\n"
#endif
