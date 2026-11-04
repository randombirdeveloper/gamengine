#ifndef TEST_GAME_FPS_ANIMATION_PRESENTATION_DEFS_H
#define TEST_GAME_FPS_ANIMATION_PRESENTATION_DEFS_H
#define TEST_ANIMATION_PRESENTATION_SUITE "fps_animation_presentation"
#define TEST_ANIMATION_PRESENTATION_CASE "independent_sample_times_and_replay_without_markers"
#define TEST_ANIMATION_PRESENTATION_OOM "production_animation_acquire_oom_rollback"
#define TEST_ANIMATION_PRESENTATION_OOM_LIMIT 2048U
#define TEST_ANIMATION_PRESENTATION_SETTINGS "required_crawler_settings_and_bounds"
#define TEST_ANIMATION_SETTINGS_MISSING "[fps.animation]\nblend_seconds = 0.12\n"
#define TEST_ANIMATION_SETTINGS_INVALID "[fps.animation]\nblend_seconds = 0.12\ncrawler_pitch_degrees = 0.0\ncrawler_lift = 0.2\n"
#endif
