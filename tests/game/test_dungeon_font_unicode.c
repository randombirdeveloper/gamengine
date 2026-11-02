#include "game/test_dungeon_font_unicode.h"
#include "framework/test_assertions.h"
#include "game/dungeon_font.h"
#include "game/dungeon_font_unicode.h"
#include "game/test_dungeon_font_unicode_defs.h"
#include "core/core_defs.h"

static void test_unicode(TestCaseContext *context)
{
    uint32_t pixels[TEST_FONT_UNICODE_WIDTH * TEST_FONT_UNICODE_HEIGHT + U32_ONE] = {0};
    const size_t count = TEST_FONT_UNICODE_WIDTH * TEST_FONT_UNICODE_HEIGHT;
    pixels[count] = TEST_FONT_UNICODE_CANARY;
    dungeon_font_draw_string(pixels, TEST_FONT_UNICODE_WIDTH, TEST_FONT_UNICODE_HEIGHT,
        TEST_FONT_UNICODE_TEXT, I32_ZERO, I32_ZERO, TEST_FONT_UNICODE_COLOR, DUNGEON_FONT_SCALE_ONE);
    uint32_t drawn = U32_ZERO;
    for (size_t index = SIZE_ZERO; index < count; index += SIZE_ONE) {
        if (pixels[index] == TEST_FONT_UNICODE_COLOR) { drawn += U32_ONE; }
    }
    TEST_CHECK_TRUE(context, drawn > U32_ZERO);
    TEST_CHECK_TRUE(context, dungeon_font_string_width(TEST_FONT_UNICODE_TEXT, DUNGEON_FONT_SCALE_ONE) ==
        (int32_t)TEST_FONT_UNICODE_CODEPOINTS * DUNGEON_FONT_TOTAL_ADVANCE);
    TEST_CHECK_TRUE(context, dungeon_font_string_width(TEST_FONT_UNICODE_ASCII, INT32_MAX) == INT32_MAX);
    TEST_CHECK_TRUE(context, dungeon_font_string_width(TEST_FONT_UNICODE_INVALID, DUNGEON_FONT_SCALE_ONE) == I32_ZERO);
    TEST_CHECK_TRUE(context, dungeon_font_unicode_rows(TEST_FONT_UNICODE_UNKNOWN) == NULL);
    dungeon_font_draw_codepoint(pixels, TEST_FONT_UNICODE_WIDTH, TEST_FONT_UNICODE_HEIGHT,
        DUNGEON_FONT_ASCII_A, INT32_MIN, INT32_MIN, TEST_FONT_UNICODE_COLOR, INT32_MAX);
    TEST_CHECK_U32_EQ(context, pixels[count], TEST_FONT_UNICODE_CANARY);
}

void test_dungeon_font_unicode_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FONT_UNICODE_CASE, test_unicode}};
    TestSuiteDesc suite = {TEST_FONT_UNICODE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
