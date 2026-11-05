#ifndef TEST_GAME_FPS_SHOT_DEFS_H
#define TEST_GAME_FPS_SHOT_DEFS_H

#define TEST_FPS_SHOT_SUITE "game.fps_shot"
#define TEST_FPS_SHOT_CASE_MUZZLE_COVER "muzzle_cover_blocks_shot"
#define TEST_FPS_SHOT_CASE_PELLETS "shotgun_pellet_damage_distribution"
#define TEST_FPS_SHOT_CASE_DUPLICATE_ID "shot_id_monotonically_advances"
#define TEST_FPS_SHOT_CASE_OVERFLOW "overflow_capacity_guards"
#define TEST_FPS_SHOT_CASE_INVALID "invalid_arguments"
#define TEST_FPS_SHOT_CASE_KNIFE_NO_RAY "knife_fire_produces_no_ray_damage"
#define TEST_FPS_SHOT_CASE_REPLAY_GUARD "duplicate_shot_result_replay_rejected"
#define TEST_FPS_SHOT_CASE_STALE_TARGET "stale_target_generation_rejected"

#define TEST_FPS_SHOT_TARGET_DIST (4.0f)
#define TEST_FPS_SHOT_COVER_PLAYER_Z (-12.0f)
#define TEST_FPS_SHOT_COVER_TARGET_Z (-8.0f)
#define TEST_FPS_SHOT_SPREAD_LEFT (-0.4f)
#define TEST_FPS_SHOT_SPREAD_RIGHT (0.4f)
#define TEST_FPS_SHOT_DELTA (0.016f)
#define TEST_FPS_SHOT_ID_TWO (2ULL)
#define TEST_FPS_SHOT_BUFFER_FACTOR (4U)
#define TEST_FPS_SHOT_CLOSE_TARGET_Z (2.0f)
#define TEST_FPS_SHOT_STALE_GEN (99U)

#endif
