#ifndef TESTS_SCRIPT_TEST_SCRIPT_BINDINGS_DEFS_H
#define TESTS_SCRIPT_TEST_SCRIPT_BINDINGS_DEFS_H

#include <stdint.h>

#define TEST_SCRIPT_BINDINGS_SUITE_NAME "script.bindings"
#define TEST_CASE_SCRIPT_BIND_MATH "script_bindings_math_vec3"
#define TEST_CASE_SCRIPT_BIND_LOG "script_bindings_engine_log"
#define TEST_CASE_SCRIPT_BIND_ALL "script_bindings_register_all"
#define TEST_CASE_SCRIPT_BIND_INVALID "script_bindings_invalid_arguments"

#define TEST_VEC3_A_X ((float)1.0f)
#define TEST_VEC3_A_Y ((float)2.0f)
#define TEST_VEC3_A_Z ((float)3.0f)
#define TEST_VEC3_B_X ((float)4.0f)
#define TEST_VEC3_B_Y ((float)5.0f)
#define TEST_VEC3_B_Z ((float)6.0f)
#define TEST_VEC3_EXPECTED_DOT ((float)32.0f)

#endif
