#ifndef TEST_GAME_FPS_SCENARIO_DEFS_H
#define TEST_GAME_FPS_SCENARIO_DEFS_H
#define TEST_FPS_SCENARIO_SUITE "fps_scenario"
#define TEST_FPS_SCENARIO_CASE "repeatable_shot_cover_and_interrupted_reload"
#define TEST_FPS_SCENARIO_CASE_PRESENTATION "scenario_presentation_and_reset"
#define TEST_FPS_SCENARIO_OOM "scenario_config_oom"
#define TEST_FPS_SCENARIO_OOM_LIMIT 64U
#define TEST_FPS_SCENARIO_0 "[fps.scenario]\npose = (0.0, 0.0, -26.0, 0.0)\ntarget = (0.0, 0.0, -21.0, 500.0)\ntiming = (0.016666667, 1.0, 1.0, 0.0)\nactions = (2.0, 0.0, 0.0, 0.0)\nmonster_kind = 0\nlook_pitch_degrees = 0.0\ntraining_target = false\n"
#define TEST_FPS_SCENARIO_1 "[fps.scenario]\npose = (0.0, 0.0, -18.0, 0.0)\ntarget = (0.0, 0.0, -14.0, 500.0)\ntiming = (0.016666667, 1.0, 1.0, 0.0)\nactions = (2.0, 0.0, 0.0, 0.0)\nmonster_kind = 0\nlook_pitch_degrees = 0.0\ntraining_target = false\n"
#define TEST_FPS_SCENARIO_2 "[fps.scenario]\npose = (0.0, 0.0, -26.0, 0.0)\ntarget = (0.0, 0.0, -21.0, 500.0)\ntiming = (0.016666667, 12.0, 1.0, 2.0)\nactions = (2.0, 10.0, 0.0, 0.0)\nmonster_kind = 0\nlook_pitch_degrees = 0.0\ntraining_target = false\n"
#define TEST_FPS_SCENARIO_3 "[fps.scenario]\npose = (0.0, 0.0, -26.0, 0.0)\ntarget = (-2.5, 0.0, -22.0, 500.0)\ntiming = (0.016666667, 30.0, 0.0, 0.0)\nactions = (2.0, 0.0, 0.0, 0.0)\nmonster_kind = 1\nlook_pitch_degrees = 15.0\ntraining_target = false\n"
#define TEST_FPS_SCENARIO_CONFIGS {TEST_FPS_SCENARIO_0, TEST_FPS_SCENARIO_1, TEST_FPS_SCENARIO_2, TEST_FPS_SCENARIO_3}
#endif
