#ifndef TESTS_GAME_TEST_FPS_RELOAD_STATE_DEFS_H
#define TESTS_GAME_TEST_FPS_RELOAD_STATE_DEFS_H

#include "core/core_defs.h"

#define TEST_RELOAD_SUITE "game.fps_reload_state"
#define TEST_RELOAD_CASE_CANCEL_BEFORE_REMOVE "reload_cancel_before_remove_preserves_mag"
#define TEST_RELOAD_CASE_CANCEL_AFTER_REMOVE "reload_cancel_after_remove_leaves_absent"
#define TEST_RELOAD_CASE_SHOTGUN_TUBE "reload_shotgun_tube_incremental_shells"
#define TEST_RELOAD_CASE_EMPTY_VS_TACTICAL "reload_empty_vs_tactical_sequence"
#define TEST_RELOAD_CASE_RESERVE_GUARDS "reload_zero_reserve_and_full_mag_guards"
#define TEST_RELOAD_CASE_INVALID_GUARDS "reload_invalid_argument_guards"
#define TEST_RELOAD_CASE_BIG_DT_VS_SUBSTEP "reload_big_dt_vs_substep_parity"
#define TEST_RELOAD_CASE_CANCEL_EACH_STAGE "reload_cancel_at_each_stage_safety"

#define TEST_RELOAD_MAG_CAP 30U
#define TEST_RELOAD_MAG_HALF 15U
#define TEST_RELOAD_RESERVE_PLENTY 90U
#define TEST_RELOAD_RESERVE_LOW 10U
#define TEST_RELOAD_SHOTGUN_CAP 8U
#define TEST_RELOAD_SHOTGUN_CURRENT 3U

#define TEST_RELOAD_DT_STEP 0.05f
#define TEST_RELOAD_DT_INVALID (-0.01f)
#define TEST_RELOAD_BIG_DT 4.0f
#define TEST_RELOAD_SUBSTEP_DT 0.02f
#define TEST_RELOAD_SUBSTEP_COUNT 200U

#endif
