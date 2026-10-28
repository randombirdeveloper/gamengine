#ifndef TESTS_CORE_TEST_STRING_VIEW_DEFS_H
#define TESTS_CORE_TEST_STRING_VIEW_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_STRING_VIEW_SUITE_NAME "core.string_view"
#define TEST_CASE_SV_CONSTRUCTION_AND_EQUALITY "construction_equality_prefix_and_suffix"
#define TEST_CASE_SV_SLICE_AND_BOUNDS "slice_enforces_strict_bounds_and_overflow_guards"
#define TEST_CASE_SV_TRIM_AND_FIND "trim_ascii_whitespace_and_find_byte"
#define TEST_CASE_SV_BYTE_SPAN "byte_span_conversions_and_null_guards"

#define TEST_SV_SAMPLE_ALPHA "engine.renderer.pass"
#define TEST_SV_SAMPLE_BETA "engine.renderer.mesh"
#define TEST_SV_PREFIX "engine."
#define TEST_SV_SUFFIX ".pass"
#define TEST_SV_MIDDLE "renderer"
#define TEST_SV_PADDED "  \t\r\nhello_utf8\n\t  "
#define TEST_SV_TRIMMED "hello_utf8"
#define TEST_SV_ALL_WS " \t\r\n "

#define TEST_SV_LEN_TWENTY ((size_t)20U)
#define TEST_SV_OFFSET_SEVEN ((size_t)7U)
#define TEST_SV_LEN_EIGHT ((size_t)8U)
#define TEST_SV_LEN_FIVE ((size_t)5U)
#define TEST_SV_EXPECTED_DOT_INDEX ((size_t)6U)
#define TEST_SV_CHAR_DOT '.'
#define TEST_SV_CHAR_MISSING 'z'
#define TEST_SV_RAW_BYTE_A ((uint8_t)0x10U)
#define TEST_SV_RAW_BYTE_B ((uint8_t)0x20U)
#define TEST_SV_RAW_BYTE_C ((uint8_t)0x30U)
#define TEST_SV_RAW_LEN ((size_t)3U)

#endif
