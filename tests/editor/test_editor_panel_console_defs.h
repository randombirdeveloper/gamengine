#ifndef TESTS_EDITOR_TEST_EDITOR_PANEL_CONSOLE_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_PANEL_CONSOLE_DEFS_H

#include <stdint.h>

#define TEST_CONSOLE_SUITE_NAME "editor.console"
#define TEST_CASE_CONSOLE_INIT "editor_panel_console_init_and_log"
#define TEST_CASE_CONSOLE_CLEAR "editor_panel_console_clear_and_ring"
#define TEST_CASE_CONSOLE_MASK "editor_panel_console_severity_mask"
#define TEST_CASE_CONSOLE_INVALID "editor_panel_console_invalid_arguments"

#define TEST_CONSOLE_MSG_INFO "System initialized successfully."
#define TEST_CONSOLE_MSG_WARN "Low memory warning."
#define TEST_CONSOLE_MSG_ERR "Failed to load texture."
#define TEST_CONSOLE_TIMESTAMP ((uint64_t)12345678ULL)

#endif
