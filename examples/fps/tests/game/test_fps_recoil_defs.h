#ifndef TEST_FPS_RECOIL_DEFS_H
#define TEST_FPS_RECOIL_DEFS_H

#define TEST_FPS_RECOIL_SUITE "fps_recoil"
#define TEST_FPS_RECOIL_CASE_CLIMB "recoil_pitch_and_yaw_climb"
#define TEST_FPS_RECOIL_CASE_KNIFE "knife_produces_zero_recoil"
#define TEST_FPS_RECOIL_CASE_STANCE_MOVE "stance_and_movement_multipliers"
#define TEST_FPS_RECOIL_CASE_SLOT_SWITCH "slot_switch_preserves_timers_resets_recoil"
#define TEST_FPS_RECOIL_CASE_DETERMINISTIC "deterministic_pellet_spread"
#define TEST_FPS_RECOIL_CASE_RECOVERY "recoil_recovery_over_time"
#define TEST_FPS_RECOIL_CASE_CROSSHAIR "crosshair_gap_scaling"
#define TEST_FPS_RECOIL_CASE_INVALID "invalid_arguments"
#define TEST_FPS_RECOIL_CASE_PROFILES "profiles_distinct"

#define TEST_FPS_RECOIL_BURST_SHOTS (30U)
#define TEST_FPS_RECOIL_TEN_SHOTS (10U)
#define TEST_FPS_RECOIL_STEP_DT (0.0166667f)
#define TEST_FPS_RECOIL_LONG_RECOVERY_SECS (2.0f)
#define TEST_FPS_RECOIL_STANCE_EPSILON (0.001f)
#define TEST_FPS_RECOIL_SHOT_ID_A (1001ULL)
#define TEST_FPS_RECOIL_SHOT_ID_B (1002ULL)
#define TEST_FPS_RECOIL_PELLET_ZERO (0U)
#define TEST_FPS_RECOIL_PELLET_ONE (1U)
#define TEST_FPS_RECOIL_PELLET_SEVEN (7U)
#define TEST_FPS_RECOIL_PELLET_COUNT_EIGHT (8U)
#define TEST_FPS_RECOIL_PELLET_COUNT_ONE (1U)
#define TEST_FPS_RECOIL_SPREAD_DEG (3.5f)
#define TEST_FPS_RECOIL_HUGE_SPREAD (100.0f)
#define TEST_FPS_RECOIL_SPREAD_RAD (0.0610865f)
#define TEST_FPS_RECOIL_TINY_DT (0.05f)

#endif
