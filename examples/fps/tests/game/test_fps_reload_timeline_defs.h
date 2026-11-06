#ifndef TESTS_GAME_TEST_FPS_RELOAD_TIMELINE_DEFS_H
#define TESTS_GAME_TEST_FPS_RELOAD_TIMELINE_DEFS_H
#define TEST_RELOAD_TIMELINE_SUITE "game.fps_reload_timeline"
#define TEST_RELOAD_TIMELINE_LOAD "production_clip_timelines_and_invalid_markers"
#define TEST_RELOAD_TIMELINE_OOM "timeline_asset_load_rolls_back"
#define TEST_RELOAD_TIMELINE_GUARDS "missing_duplicate_nonfinite_and_unordered_markers"
#define TEST_RELOAD_TIMELINE_OOM_LIMIT 1024U
#define TEST_RELOAD_MARKERS {{"lower", 1U, 0.2F}, {"mag_out", 2U, 0.45F}, {"withdrawn", 3U, 0.8F}, {"mag_in", 4U, 1.25F}, {"seat", 5U, 1.55F}, {"chamber", 6U, 1.85F}, {"ready", 7U, 1.95F}}
#define TEST_RELOAD_DURATION 1.95F
#endif
