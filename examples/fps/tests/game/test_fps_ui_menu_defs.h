#ifndef TESTS_GAME_TEST_FPS_UI_MENU_DEFS_H
#define TESTS_GAME_TEST_FPS_UI_MENU_DEFS_H

#define TEST_FPS_UI_MENU_SUITE "fps_ui_menu"
#define TEST_FPS_UI_MENU_CASE_INIT "init_defaults"
#define TEST_FPS_UI_MENU_CASE_PAUSE "set_screen_pause"
#define TEST_FPS_UI_MENU_CASE_NAV "nav_up_down"
#define TEST_FPS_UI_MENU_CASE_ACT "activate"
#define TEST_FPS_UI_MENU_CASE_MOUSE "mouse_interaction"
#define TEST_FPS_UI_MENU_CASE_SCREENS "screens_victory_gameover"
#define TEST_FPS_UI_MENU_CASE_HELP "screen_help"
#define TEST_FPS_UI_MENU_CASE_PREFS "prefs_load_save"
#define TEST_FPS_UI_MENU_CASE_WIDGETS "widget_building"
#define TEST_FPS_UI_MENU_CASE_ARGS "invalid_args"
#define TEST_FPS_UI_MENU_CASE_FLOW "flow_help_settings"
#define TEST_FPS_UI_MENU_CASE_LANDING "landing_and_save_slots"

#define TEST_FPS_MENU_WIDTH 1920.0f
#define TEST_FPS_MENU_HEIGHT 1080.0f
#define TEST_FPS_MENU_OUTSIDE_X (-50.0f)
#define TEST_FPS_MENU_OUTSIDE_Y (-50.0f)

#define TEST_FPS_MENU_PREFS_FILE "@user://test_ui_prefs.cfg"
#define TEST_FPS_MENU_MISSING_URI "@user://missing_ui_prefs.cfg"
#define TEST_FPS_MENU_CORRUPT_FILE "corrupt_ui_prefs.cfg"
#define TEST_FPS_MENU_CORRUPT_URI "@user://corrupt_ui_prefs.cfg"
#define TEST_FPS_MENU_CORRUPT_DATA "[ui_preferences]\nversion = 99\nlocale = \"unknown\"\ntext_scale = 9.0\nreduced_motion = false\n"
#define TEST_FPS_MENU_PAUSE_ITEMS 4U
#define TEST_FPS_MENU_LANDING_ITEMS_NO_SAVE 4U
#define TEST_FPS_MENU_LANDING_ITEMS_WITH_SAVE 5U
#define TEST_FPS_MENU_LAST_PAUSE_INDEX 3
#define TEST_FPS_MENU_SETTINGS_INDEX 2
#define TEST_FPS_MENU_HELP_INDEX 3
#define TEST_FPS_MENU_CONTROL_COUNT 18U
#define TEST_FPS_MENU_EPSILON 0.01f
#define TEST_FPS_MENU_STR_USER "user"

#endif
