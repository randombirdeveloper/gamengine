#ifndef TESTS_GAME_TEST_DUNGEON_FONT_DEFS_H
#define TESTS_GAME_TEST_DUNGEON_FONT_DEFS_H

#include <stdint.h>

#define TEST_FONT_SUITE_NAME "test_dungeon_font"
#define TEST_FONT_CASE_NOMINAL "nominal_draw_and_width"
#define TEST_FONT_CASE_BOUNDS "null_and_bounds_guards"
#define TEST_FONT_CASE_UINT "draw_uint32"

#define TEST_FONT_BUFFER_W ((uint32_t)64U)
#define TEST_FONT_BUFFER_H ((uint32_t)32U)
#define TEST_FONT_POS_X ((int32_t)4)
#define TEST_FONT_POS_Y ((int32_t)4)
#define TEST_FONT_COLOR ((uint32_t)0xFFFFFFFFU)
#define TEST_FONT_SAMPLE_STR "TEST:123"
#define TEST_FONT_SAMPLE_VAL ((uint32_t)42U)

#endif
