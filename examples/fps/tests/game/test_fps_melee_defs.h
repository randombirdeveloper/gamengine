#ifndef TESTS_GAME_TEST_FPS_MELEE_DEFS_H
#define TESTS_GAME_TEST_FPS_MELEE_DEFS_H

#include "core/core_defs.h"

#define TEST_MELEE_SUITE "game.fps_melee"
#define TEST_MELEE_CASE_MISS "melee_miss_produces_slash_only"
#define TEST_MELEE_CASE_CONTACT "melee_contact_detects_target"
#define TEST_MELEE_CASE_WALL "melee_wall_blocks_contact"
#define TEST_MELEE_CASE_MULTI "melee_multi_target_single_hit_policy"
#define TEST_MELEE_CASE_BACKSTAB "melee_backstab_angle_evaluation"
#define TEST_MELEE_CASE_CANCEL "melee_cancel_in_all_phases"
#define TEST_MELEE_CASE_GUARDS "melee_invalid_argument_guards"

#define TEST_MELEE_DT 0.05f
#define TEST_MELEE_DT_STEP 0.0166667f
#define TEST_MELEE_DT_INVALID (-0.01f)
#define TEST_MELEE_SLASH_DMG 55U
#define TEST_MELEE_BACKSTAB_DMG 175U
#define TEST_MELEE_YAW_FRONT 180.0f

#endif
