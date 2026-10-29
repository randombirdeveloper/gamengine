#ifndef TESTS_EDITOR_TEST_EDITOR_FONT_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_FONT_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_EDITOR_FONT_SUITE_NAME "editor.font"
#define TEST_CASE_EDITOR_FONT_CHAR_STRING "editor_font_char_and_string"
#define TEST_CASE_EDITOR_FONT_UINT_WIDTH "editor_font_uint32_and_width"
#define TEST_CASE_EDITOR_FONT_NULL_GUARDS "editor_font_null_guards"

#define TEST_EDITOR_FONT_BUF_WIDTH ((uint32_t)64U)
#define TEST_EDITOR_FONT_BUF_HEIGHT ((uint32_t)32U)
#define TEST_EDITOR_FONT_COLOR ((uint32_t)0xFFFFFFFFU)
#define TEST_EDITOR_FONT_ZERO_U32 ((uint32_t)0U)
#define TEST_EDITOR_FONT_ZERO_I32 ((int32_t)0)
#define TEST_EDITOR_FONT_ZERO_I64 ((int64_t)0)
#define TEST_EDITOR_FONT_ONE_I32 ((int32_t)1)
#define TEST_EDITOR_FONT_ONE_SZ ((size_t)1U)
#define TEST_EDITOR_FONT_ZERO_SZ ((size_t)0U)
#define TEST_EDITOR_FONT_TEST_VAL ((uint32_t)1234U)
#define TEST_EDITOR_FONT_CHAR_A ((char)'A')
#define TEST_EDITOR_FONT_STR_TEST "ABC 123"

#endif
