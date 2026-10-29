#ifndef TESTS_GAME_TEST_DUNGEON_UI_DEFS_H
#define TESTS_GAME_TEST_DUNGEON_UI_DEFS_H

#include <stdint.h>

#define TEST_UI_SUITE_NAME "test_dungeon_ui"
#define TEST_UI_CASE_HUD "hud_rendering"
#define TEST_UI_CASE_VICTORY "victory_screen"
#define TEST_UI_CASE_GAMEOVER "game_over_screen"
#define TEST_UI_CASE_BOUNDS "bounds_and_null_guards"

#define TEST_UI_WIDTH ((uint32_t)640U)
#define TEST_UI_HEIGHT ((uint32_t)360U)
#define TEST_UI_PIXELS_BYTES ((size_t)(640U * 360U * sizeof(uint32_t)))
#define TEST_UI_SEED ((uint64_t)42ULL)
#define TEST_UI_TIME_A ((float)1.25f)
#define TEST_UI_TIME_B ((float)2.5f)

#define TEST_UI_U32_ZERO (0U)
#define TEST_UI_U32_ONE (1U)
#define TEST_UI_STEP_ONE ((size_t)1)
#define TEST_UI_CANARY_HEX ((uint32_t)0x12345678U)

#endif
