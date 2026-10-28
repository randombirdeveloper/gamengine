#ifndef TESTS_INPUT_TEST_INPUT_BINDING_LOADER_DEFS_H
#define TESTS_INPUT_TEST_INPUT_BINDING_LOADER_DEFS_H

#include <stdint.h>

#define TEST_INPUT_LOADER_SUITE_NAME "input.input_binding_loader"
#define TEST_CASE_INPUT_LOADER_SPEC_PARSING "input_binding_loader_spec_parsing"
#define TEST_CASE_INPUT_LOADER_TEXT_AND_VFS "input_binding_loader_text_and_vfs_config"

#define TEST_INPUT_LOADER_SPEC_KEY "key:space"
#define TEST_INPUT_LOADER_SPEC_MOUSE "mouse:left"
#define TEST_INPUT_LOADER_SPEC_GP "gamepad:south"
#define TEST_INPUT_LOADER_SPEC_INVALID "bad_prefix:space"

#define TEST_INPUT_LOADER_CFG_TEXT \
    "[actions]\n" \
    "jump = \"key:space\"\n" \
    "fire = \"mouse:left\"\n" \
    "[axes_2d]\n" \
    "move = \"key:d,key:a,key:w,key:s\"\n" \
    "[axes_3d]\n" \
    "move_3d = \"key:d,key:a,key:w,key:s,key:e,key:q\"\n"

#define TEST_INPUT_LOADER_VFS_URI "@config://input_bindings.cfg"

#endif
