#ifndef TESTS_UI_TEST_UI_FONT_CACHE_DEFS_H
#define TESTS_UI_TEST_UI_FONT_CACHE_DEFS_H

#include "ui/ui_font_cache_defs.h"

#define TEST_UI_FONT_CACHE_SUITE "ui.font_cache"
#define TEST_UI_FONT_CACHE_CASE_NOMINAL "cache_nominal_lookup_and_turkish"
#define TEST_UI_FONT_CACHE_CASE_GENERATION "cache_generation_stale_and_update"
#define TEST_UI_FONT_CACHE_CASE_GUARDS "cache_invalid_arguments_and_missing"

#define TEST_FONT_CACHE_GEN_1 1U
#define TEST_FONT_CACHE_GEN_2 2U
#define TEST_LOCALE_CACHE_GEN_1 1U
#define TEST_LOCALE_CACHE_GEN_2 2U

#define TEST_FONT_CACHE_GLYPH_COUNT 10U
#define TEST_FONT_CACHE_ATLAS_W 256U
#define TEST_FONT_CACHE_ATLAS_H 256U
#define TEST_FONT_CACHE_SIZE 24.0f
#define TEST_FONT_CACHE_ADVANCE 14.0f
#define TEST_FONT_CACHE_W 12.0f
#define TEST_FONT_CACHE_H 18.0f

#define TEST_CODEPOINT_ASCII_X 88U
#define TEST_CODEPOINT_MISSING 0x2702U

#endif
