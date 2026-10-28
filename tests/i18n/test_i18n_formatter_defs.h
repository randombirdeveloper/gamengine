#ifndef TESTS_I18N_TEST_I18N_FORMATTER_DEFS_H
#define TESTS_I18N_TEST_I18N_FORMATTER_DEFS_H

#include <stddef.h>

#define TEST_FMT_SUITE_NAME "i18n_formatter"
#define TEST_CASE_FMT_REORDER_ESCAPES_AND_EXTRACT "reorder_tokens_escaped_braces_and_extract"
#define TEST_CASE_FMT_MALFORMED_MISSING_AND_OOM "unclosed_braces_missing_param_and_oom"

#define TEST_FMT_TMPL_EN "Press [{key}] to open {{chest}} ({target})"
#define TEST_FMT_TMPL_TR "{target} {{sandığını}} açmak için [{key}] tuşuna basın"
#define TEST_FMT_PARAM_KEY "key"
#define TEST_FMT_PARAM_TARGET "target"
#define TEST_FMT_VAL_KEY "E"
#define TEST_FMT_VAL_TARGET_EN "Ancient Door"
#define TEST_FMT_VAL_TARGET_TR "Kadim Kapı"

#define TEST_FMT_EXP_EN "Press [E] to open {chest} (Ancient Door)"
#define TEST_FMT_EXP_TR "Kadim Kapı {sandığını} açmak için [E] tuşuna basın"

#define TEST_FMT_BAD_UNCLOSED "Hello {player"
#define TEST_FMT_BAD_EMPTY "Hello {}"
#define TEST_FMT_BAD_STRAY_CLOSE "Hello } world"
#define TEST_FMT_MAX_TOK ((size_t)8U)
#define TEST_FMT_EXP_TOK_COUNT ((size_t)2U)

#endif
