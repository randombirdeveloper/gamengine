#ifndef TESTS_SCRIPT_TEST_SCRIPT_CONTEXT_DEFS_H
#define TESTS_SCRIPT_TEST_SCRIPT_CONTEXT_DEFS_H

#include <stdint.h>

#define TEST_SCRIPT_CTX_SUITE_NAME "script.context"
#define TEST_CASE_SCRIPT_CTX_INIT "script_context_init_and_state"
#define TEST_CASE_SCRIPT_CTX_REGISTER "script_context_register_and_call"
#define TEST_CASE_SCRIPT_CTX_SCRIPTS "script_context_load_and_unload"
#define TEST_CASE_SCRIPT_CTX_INVALID "script_context_invalid_arguments"

#define TEST_SCRIPT_MAGIC_VAL ((uint32_t)777U)
#define TEST_SCRIPT_NAME_ONE "PlayerController"
#define TEST_SCRIPT_PATH_ONE "@scripts://player.lua"

#endif
