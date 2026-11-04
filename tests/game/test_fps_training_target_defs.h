#ifndef TESTS_GAME_TEST_FPS_TRAINING_TARGET_DEFS_H
#define TESTS_GAME_TEST_FPS_TRAINING_TARGET_DEFS_H

#include "game/fps_training_target_defs.h"

#define TEST_FPS_TRAINING_TARGET_SUITE "game.fps_training_target"
#define TEST_FPS_TARGET_CASE_LIFECYCLE "training_target_lifecycle"
#define TEST_FPS_TARGET_CASE_VICTORY "training_kill_does_not_affect_victory"
#define TEST_FPS_TARGET_CASE_SCENE_SPAWN "training_target_scene_spawn_is_atomic"
#define TEST_FPS_TARGET_CASE_INVALID "training_target_invalid_args"

#define TEST_FPS_TARGET_SPAWN_X ((float)5.0f)
#define TEST_FPS_TARGET_SPAWN_Y ((float)0.0f)
#define TEST_FPS_TARGET_SPAWN_Z ((float)10.0f)
#define TEST_FPS_TARGET_CUSTOM_HP ((uint32_t)250U)
#define TEST_FPS_TARGET_DAMAGE ((uint32_t)100U)
#define TEST_FPS_TARGET_LETHAL_DAMAGE ((uint32_t)300U)
#define TEST_FPS_TARGET_DELTA_TIME ((float)0.016f)
#define TEST_FPS_TARGET_LOW_HP ((uint32_t)10U)
#define TEST_FPS_TARGET_OVERKILL ((uint32_t)1000U)
#define TEST_FPS_TARGET_PERSISTENT_ID ((uint32_t)16777217U)
#define TEST_FPS_TARGET_SENTINEL_COUNT ((uint32_t)1U)
#define TEST_FPS_TARGET_SENTINEL_GENERATION ((uint32_t)77U)

#endif
