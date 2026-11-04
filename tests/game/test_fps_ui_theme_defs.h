#ifndef TESTS_GAME_TEST_FPS_UI_THEME_DEFS_H
#define TESTS_GAME_TEST_FPS_UI_THEME_DEFS_H

#define TEST_FPS_UI_THEME_SUITE "game.fps_ui_theme"
#define TEST_FPS_UI_THEME_CASE_DEFAULT "fps_ui_theme_defaults"
#define TEST_FPS_UI_THEME_CASE_LOAD "fps_ui_theme_vfs_load"
#define TEST_FPS_UI_THEME_CASE_CORRUPT "fps_ui_theme_corrupt_bounds"
#define TEST_FPS_UI_THEME_CASE_PROFILES "fps_ui_theme_profiles"
#define TEST_FPS_UI_THEME_CASE_NULL "fps_ui_theme_null_guards"
#define TEST_FPS_UI_THEME_CASE_OOM "fps_ui_theme_oom_sweep"

#define TEST_FPS_UI_CONFIG_VALID "[fps.ui.tokens]\nfont_size_primary = 30.0\nfont_size_title = 22.0\nfont_size_body = 18.0\nfont_size_caption = 14.0\nline_height_factor = 1.25\ntext_scale = 1.2\n\n[fps.ui.safe_area]\nmargin_compact = 14.0\nmargin_hd = 22.0\nmargin_fhd = 30.0\nmargin_qhd = 38.0\nwidget_padding = 10.0\ngap_spacing = 6.0\n\n[fps.ui.profiles]\ncompact_max_h = 500.0\nhd_max_h = 850.0\nfhd_max_h = 1250.0\n"

#define TEST_FPS_UI_CONFIG_CORRUPT "[fps.ui.tokens]\nfont_size_primary = 999.0\nline_height_factor = -1.0\ntext_scale = 99.0\n\n[fps.ui.safe_area]\nmargin_compact = -5.0\n"

#define TEST_FPS_UI_THEME_EPSILON 0.001f
#define TEST_FPS_UI_THEME_OOM_LIMIT 32U

#endif
