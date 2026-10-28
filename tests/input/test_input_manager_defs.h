#ifndef TESTS_INPUT_TEST_INPUT_MANAGER_DEFS_H
#define TESTS_INPUT_TEST_INPUT_MANAGER_DEFS_H

#include <stdint.h>

#define TEST_INPUT_MGR_SUITE_NAME "input.input_manager"
#define TEST_CASE_INPUT_MGR_PIPELINE "input_manager_events_actions_and_axes"
#define TEST_CASE_INPUT_MGR_PROMPT_AND_OOM "input_manager_localized_prompt_and_oom"

#define TEST_INPUT_MGR_ACTION_JUMP "jump"
#define TEST_INPUT_MGR_AXIS_MOVE "move"
#define TEST_INPUT_MGR_AXIS_MOVE3D "move_3d"
#define TEST_INPUT_MGR_VFS_URI "@config://input_bindings.cfg"
#define TEST_INPUT_MGR_PROMPT_KEY "input.bindings.key_space"
#define TEST_INPUT_MGR_EXPECTED_PROMPT_EN "Space"
#define TEST_INPUT_MGR_EXPECTED_PROMPT_TR "Bo\xC5\x9Fluk"
#define TEST_INPUT_MGR_LOCALE_TR "tr-TR"
#define TEST_INPUT_MGR_LOCALE_EN "en-US"

#endif
