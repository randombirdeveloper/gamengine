#ifndef TESTS_UI_TEST_UI_TEXT_SHAPER_DEFS_H
#define TESTS_UI_TEST_UI_TEXT_SHAPER_DEFS_H

#define TEST_UI_SHAPER_SUITE "ui.text_shaper"
#define TEST_UI_SHAPER_CASE_NOMINAL "shaper_nominal_and_turkish"
#define TEST_UI_SHAPER_CASE_WRAPPING "shaper_wrapping_and_alignment"
#define TEST_UI_SHAPER_CASE_BUFFER "shaper_buffer_and_long_tokens"
#define TEST_UI_SHAPER_CASE_CACHED "shaper_cached_fast_lookup"

#define TEST_FONT_ATLAS_W 256U
#define TEST_FONT_ATLAS_H 256U
#define TEST_FONT_SIZE 16.0f
#define TEST_GLYPH_COUNT 10U
#define TEST_GLYPH_ADVANCE 10.0f
#define TEST_GLYPH_W 8.0f
#define TEST_GLYPH_H 12.0f
#define TEST_WRAP_MAX_W 35.0f
#define TEST_LONG_TOKEN_MAX_W 25.0f

#define TEST_CODEPOINT_A 65U
#define TEST_CODEPOINT_B 66U
#define TEST_CODEPOINT_C 67U
#define TEST_CODEPOINT_TURKISH_C 0x00E7U
#define TEST_CODEPOINT_TURKISH_G 0x011FU
#define TEST_CODEPOINT_TURKISH_I 0x0131U

#endif
