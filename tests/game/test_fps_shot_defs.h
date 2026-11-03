#ifndef TEST_GAME_FPS_SHOT_DEFS_H
#define TEST_GAME_FPS_SHOT_DEFS_H

#define TEST_FPS_SHOT_SUITE "game.fps_shot"
#define TEST_FPS_SHOT_CASE_MUZZLE_COVER "muzzle_cover_blocks_shot"
#define TEST_FPS_SHOT_CASE_PELLETS "shotgun_pellet_damage_distribution"
#define TEST_FPS_SHOT_CASE_DUPLICATE_ID "shot_id_monotonically_advances"
#define TEST_FPS_SHOT_CASE_OVERFLOW "overflow_capacity_guards"
#define TEST_FPS_SHOT_CASE_INVALID "invalid_arguments"

#define TEST_FPS_SHOT_TARGET_DIST (4.0f)
#define TEST_FPS_SHOT_COVER_PLAYER_Z (-12.0f)
#define TEST_FPS_SHOT_COVER_TARGET_Z (-8.0f)
#define TEST_FPS_SHOT_SPREAD_LEFT (-0.4f)
#define TEST_FPS_SHOT_SPREAD_RIGHT (0.4f)
#define TEST_FPS_SHOT_DELTA (0.016f)
#define TEST_FPS_SHOT_ID_TWO (2ULL)
#define TEST_FPS_SHOT_BUFFER_FACTOR (4U)

#endif
