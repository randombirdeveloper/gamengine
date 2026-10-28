#ifndef TESTS_CONFIG_TEST_CONFIG_PARSER_DEFS_H
#define TESTS_CONFIG_TEST_CONFIG_PARSER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_CFG_PARSE_SUITE_NAME "config_parser"
#define TEST_CASE_CFG_PARSE_FULL_GRAMMAR_AND_CLI "parse_sections_tuples_arrays_vfs_and_cli"
#define TEST_CASE_CFG_PARSE_SYNTAX_ERRORS_AND_OOM "malformed_syntax_trailing_and_oom"

#define TEST_CFG_PARSE_DOC \
    "[renderer.window]\n" \
    "width = 1600\n" \
    "resizable = true\n" \
    "clear_rgba = (0.1, 0.2, 0.3, 1.0)\n" \
    "modes = [\"windowed\", \"fullscreen\"]\n"

#define TEST_CFG_PARSE_KEY_WIDTH "renderer.window.width"
#define TEST_CFG_PARSE_KEY_RESIZABLE "renderer.window.resizable"
#define TEST_CFG_PARSE_KEY_CLEAR "renderer.window.clear_rgba"
#define TEST_CFG_PARSE_KEY_MODES "renderer.window.modes"

#define TEST_CFG_PARSE_EXP_WIDTH_INIT ((int64_t)1600LL)
#define TEST_CFG_PARSE_EXP_WIDTH_CLI ((int64_t)2560LL)
#define TEST_CFG_PARSE_EXP_ALPHA 1.0
#define TEST_CFG_PARSE_EXP_MODE_0 "windowed"
#define TEST_CFG_PARSE_EXP_MODES_CNT ((size_t)2U)

#define TEST_CFG_CLI_ARG_FLAG "--set"
#define TEST_CFG_CLI_ARG_WIDTH "renderer.window.width=2560"
#define TEST_CFG_CLI_ARG_RESIZ "--set=renderer.window.resizable=false"

#define TEST_CFG_BAD_ORPHAN_ASSIGN "width = 1600\n"
#define TEST_CFG_BAD_MIXED_ARRAY "[s]\na = [1, \"two\"]\n"
#define TEST_CFG_BAD_TRAILING_ARRAY "[s]\na = [1, 2] extra\n"
#define TEST_CFG_BAD_SINGLE_TUPLE "[s]\nv = (1.0)\n"

#define TEST_CFG_VFS_SCHEME "config"
#define TEST_CFG_VFS_FILE "window.cfg"
#define TEST_CFG_VFS_URI "@config://window.cfg"
#define TEST_CFG_VFS_PRIO ((int32_t)10)
#define TEST_CFG_VFS_TICKS ((uint64_t)10ULL)

#endif
