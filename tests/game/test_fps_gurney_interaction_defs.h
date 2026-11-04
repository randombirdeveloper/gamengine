#ifndef TEST_GAME_FPS_GURNEY_INTERACTION_DEFS_H
#define TEST_GAME_FPS_GURNEY_INTERACTION_DEFS_H

#include "game/fps_gurney_interaction_defs.h"

#define TEST_FPS_GURNEY_SUITE_NAME "fps_gurney_interaction"
#define TEST_FPS_GURNEY_CASE_INVALID "rejects_invalid_args_and_out_of_reach"
#define TEST_FPS_GURNEY_CASE_OCCUPANCY "enforces_occupancy_isolation_and_los_guard"
#define TEST_FPS_GURNEY_CASE_PHASES "steps_approach_lowering_lying_look_and_snapshot"
#define TEST_FPS_GURNEY_CASE_EXITS "handles_both_exits_blocked_then_cleared_exit"
#define TEST_FPS_GURNEY_CASE_DAMAGE_RESET "processes_damage_while_lying_and_releases_on_death_restart_pause"

#define TEST_GURNEY_ROOM_0 0U
#define TEST_GURNEY_POS_X 0.0f
#define TEST_GURNEY_POS_Z (-18.0f)
#define TEST_GURNEY_YAW_DEG 0.0f
#define TEST_GURNEY_PLAYER_NEAR_X (-1.15f)
#define TEST_GURNEY_PLAYER_NEAR_Z (-18.0f)
#define TEST_GURNEY_PLAYER_FAR_Z (-12.0f)
#define TEST_GURNEY_OCCLUDER_X (-2.5f)
#define TEST_GURNEY_PLAYER_BEHIND_X (-4.0f)
#define TEST_GURNEY_DIM_X 1.1f
#define TEST_GURNEY_DIM_Y 0.88f
#define TEST_GURNEY_DIM_Z 2.3f
#define TEST_GURNEY_DT_TICK 0.016f
#define TEST_GURNEY_STEP_LIMIT 40U
#define TEST_GURNEY_YAW_LARGE 120.0f
#define TEST_GURNEY_PITCH_LARGE 80.0f
#define TEST_GURNEY_GEN_1 1U
#define TEST_GURNEY_GEN_2 2U
#define TEST_GURNEY_MONSTER_NEAR_Z (-18.0f)

#endif
