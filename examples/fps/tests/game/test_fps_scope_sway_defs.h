#ifndef TESTS_GAME_TEST_FPS_SCOPE_SWAY_DEFS_H
#define TESTS_GAME_TEST_FPS_SCOPE_SWAY_DEFS_H

#define TEST_FPS_SCOPE_SWAY_SUITE "game.fps_scope_sway"
#define TEST_FPS_SCOPE_SWAY_CASE_AMPLITUDE "amplitude_by_stance_and_motion"
#define TEST_FPS_SCOPE_SWAY_CASE_BREATH_FSM "breath_hold_exhaust_and_recovery"
#define TEST_FPS_SCOPE_SWAY_CASE_FRAMERATE "framerate_invariance_30_60_144"
#define TEST_FPS_SCOPE_SWAY_CASE_INVALID "invalid_arguments"

#define TEST_SWAY_TOLERANCE (0.001f)
#define TEST_SWAY_APPROX_TOLERANCE (0.01f)
#define TEST_SWAY_DELTA_30 (1.0f / 30.0f)
#define TEST_SWAY_DELTA_60 (1.0f / 60.0f)
#define TEST_SWAY_DELTA_144 (1.0f / 144.0f)

#define TEST_SWAY_STEPS_30 (30U)
#define TEST_SWAY_STEPS_60 (60U)
#define TEST_SWAY_STEPS_144 (144U)
#define TEST_SWAY_HOLD_CYCLES (3U)

#endif
