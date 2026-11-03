#ifndef TESTS_GAME_TEST_FPS_HUD_MODEL_DEFS_H
#define TESTS_GAME_TEST_FPS_HUD_MODEL_DEFS_H

#include "game/fps_hud_model_defs.h"

#define TEST_FPS_HUD_MODEL_SUITE "game.fps_hud_model"
#define TEST_FPS_HUD_CASE_PROJECT "projects_visible_enemy"
#define TEST_FPS_HUD_CASE_OCCLUDED "occluded_behind_wall"
#define TEST_FPS_HUD_CASE_BEHIND "target_behind_camera"
#define TEST_FPS_HUD_CASE_ZERO_HP "zero_max_health_guard"
#define TEST_FPS_HUD_CASE_HIT_MARKER "hit_marker_and_damage_feed"
#define TEST_FPS_HUD_CASE_INVALID "hud_model_invalid_args"

#define TEST_FPS_HUD_SCREEN_W ((uint32_t)1280U)
#define TEST_FPS_HUD_SCREEN_H ((uint32_t)720U)
#define TEST_FPS_HUD_FRONT_Z ((float)8.0f)
#define TEST_FPS_HUD_BEHIND_Z ((float)-8.0f)
#define TEST_FPS_HUD_MONSTER_HP ((uint32_t)100U)
#define TEST_FPS_HUD_MONSTER_MAX_HP ((uint32_t)200U)
#define TEST_FPS_HUD_DMG ((uint32_t)45U)
#define TEST_FPS_HUD_TICK_DT ((float)0.1f)
#define TEST_FPS_HUD_EXPIRE_DT ((float)0.3f)
#define TEST_FPS_HUD_COVER_PLAYER_Z ((float)-12.0f)
#define TEST_FPS_HUD_COVER_TARGET_Z ((float)-8.0f)
#define TEST_FPS_HUD_FOV_DEG ((float)75.0f)
#define TEST_FPS_HUD_NEAR_PLANE ((float)0.1f)
#define TEST_FPS_HUD_FAR_PLANE ((float)100.0f)

#endif
