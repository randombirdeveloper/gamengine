#ifndef TESTS_GAME_TEST_FPS_UI_PALETTE_DEFS_H
#define TESTS_GAME_TEST_FPS_UI_PALETTE_DEFS_H
#define TEST_PALETTE_SUITE "fps_ui_palette"
#define TEST_PALETTE_CASE "palette_defaults_optional_complete_schema_and_rollback"
#define TEST_PALETTE_VALID "[fps.ui.palette]\nbackground = (0.035, 0.055, 0.078, 0.98)\nsurface = (0.055, 0.085, 0.115, 0.96)\nraised = (0.09, 0.14, 0.18, 0.98)\nborder = (0.22, 0.3, 0.35, 0.8)\ntext = (0.94, 0.94, 0.9, 1.0)\nmuted = (0.57, 0.65, 0.69, 1.0)\naccent = (1.0, 0.27, 0.33, 1.0)\nteal = (0.36, 0.91, 0.78, 1.0)\ndanger = (1.0, 0.18, 0.25, 1.0)\narmor = (0.32, 0.67, 0.95, 1.0)\n"
#define TEST_PALETTE_PARTIAL "[fps.ui.palette]\nbackground = (0.1, 0.2, 0.3, 1.0)\n"
#define TEST_PALETTE_INVALID "[fps.ui.palette]\nbackground = (5.0, 0.0, 0.0, 1.0)\n"
#endif
