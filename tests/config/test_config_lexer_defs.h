#ifndef TESTS_CONFIG_TEST_CONFIG_LEXER_DEFS_H
#define TESTS_CONFIG_TEST_CONFIG_LEXER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_CFG_LEX_SUITE_NAME "config_lexer"
#define TEST_CASE_CFG_LEX_TOKENS_AND_UNESCAPE "tokenize_all_kinds_and_unescape"
#define TEST_CASE_CFG_LEX_ERRORS_UTF8_AND_OOM "syntax_errors_malformed_utf8_and_oom"

#define TEST_CFG_LEX_SAMPLE "[sec.sub]\nflag = true\ncount = -42\npi = 3.5\nmsg = \"Hi\\n\\\"Türkçe\\\"\"\n"
#define TEST_CFG_LEX_RAW_ESCAPED "Hi\\n\\\"Türkçe\\\""
#define TEST_CFG_LEX_UNESCAPED_EXP "Hi\n\"Türkçe\""

#define TEST_CFG_LEX_BAD_UNCLOSED "msg = \"unterminated"
#define TEST_CFG_LEX_BAD_ESCAPE "a\\q"
#define TEST_CFG_LEX_BAD_TOKEN "@invalid"
#define TEST_CFG_LEX_BAD_UTF8_LEN ((size_t)2U)
#define TEST_CFG_LEX_BAD_UTF8_B0 ((uint8_t)0xC0U)
#define TEST_CFG_LEX_BAD_UTF8_B1 ((uint8_t)0xAFU)

#endif
