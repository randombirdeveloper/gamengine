#ifndef TESTS_GAMEPLAY_TEST_CHARACTER_CONTROLLER_DEFS_H
#define TESTS_GAMEPLAY_TEST_CHARACTER_CONTROLLER_DEFS_H

#include <stdint.h>

#define TEST_CONTROLLER_SUITE_NAME "gameplay.controller"
#define TEST_CASE_CTRL_INIT "character_controller_init_and_modes"
#define TEST_CASE_CTRL_SPRINT "character_controller_sprint_and_stamina"
#define TEST_CASE_CTRL_JUMP "character_controller_jump_and_gravity"
#define TEST_CASE_CTRL_INVALID "character_controller_invalid_arguments"

#define TEST_CTRL_DELTA_TIME ((float)0.016f)
#define TEST_CTRL_INPUT_X ((float)1.0f)
#define TEST_CTRL_INPUT_Z ((float)0.0f)
#define TEST_CTRL_JUMP_FORCE ((float)5.0f)

#endif
