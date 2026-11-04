#ifndef TEST_GAME_FPS_HAND_INTERACTION_DEFS_H
#define TEST_GAME_FPS_HAND_INTERACTION_DEFS_H

#include "game/fps_hand_interaction_defs.h"

#define TEST_FPS_HAND_SUITE_NAME "fps_hand_interaction"
#define TEST_FPS_HAND_CASE_INVALID "fps_hand_interaction_rejects_invalid_args"
#define TEST_FPS_HAND_CASE_DIRECTION "fps_hand_interaction_selects_away_open_direction"
#define TEST_FPS_HAND_CASE_SEQUENCE "fps_hand_interaction_steps_door_grasp_swing_release"
#define TEST_FPS_HAND_CASE_LOCKED "fps_hand_interaction_probes_locked_and_opens_unlocked"
#define TEST_FPS_HAND_CASE_CANCEL "fps_hand_interaction_handles_occlusion_cancel_and_pause"
#define TEST_FPS_HAND_CASE_FRIDGE "fps_hand_interaction_fridge_contact_and_open"

#define TEST_HAND_EPSILON 0.001f
#define TEST_HAND_DOOR_0_Z (-10.0f)
#define TEST_HAND_PLAYER_NEAR_Z (-7.8f)
#define TEST_HAND_PLAYER_OTHER_Z (-12.2f)
#define TEST_HAND_PLAYER_FAR_Z 10.0f
#define TEST_HAND_LOCKED_PLAYER_X 0.0f
#define TEST_HAND_LOCKED_PLAYER_Z 18.0f
#define TEST_HAND_DT_SMALL 0.02f
#define TEST_HAND_DT_STEP 0.05f
#define TEST_HAND_MAX_STEPS 40u
#define TEST_HAND_DOOR_0 0u
#define TEST_HAND_DOOR_LOCKED 7u
#define TEST_HAND_FRIDGE_INDEX 0u
#define TEST_HAND_FRIDGE_POS_Z (-15.0f)
#define TEST_HAND_FRIDGE_PLAYER_Z (-14.0f)

#endif
