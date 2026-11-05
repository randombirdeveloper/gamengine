#ifndef TESTS_GAME_TEST_DUNGEON_MENU_DEFS_H
#define TESTS_GAME_TEST_DUNGEON_MENU_DEFS_H

#include <stdint.h>

#define TEST_MENU_SUITE_NAME "dungeon_menu"
#define TEST_MENU_CASE_LIFECYCLE "lifecycle_toggle"
#define TEST_MENU_CASE_NAV "navigation_actions"
#define TEST_MENU_CASE_RENDER "render_crt"
#define TEST_MENU_CASE_BOUNDS "bounds_guards"
#define TEST_MENU_CASE_OOM "oom_sweep"

#define TEST_MENU_FB_W (400U)
#define TEST_MENU_FB_H (300U)
#define TEST_MENU_OOM_MAX_CALLS (8U)

#endif
