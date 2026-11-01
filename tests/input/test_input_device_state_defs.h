#ifndef TESTS_INPUT_TEST_INPUT_DEVICE_STATE_DEFS_H
#define TESTS_INPUT_TEST_INPUT_DEVICE_STATE_DEFS_H

#include <stdint.h>

#define TEST_INPUT_DEV_SUITE_NAME "input.input_device_state"
#define TEST_CASE_INPUT_DEV_KEYBOARD_MOUSE "input_device_keyboard_and_mouse_edges"
#define TEST_CASE_INPUT_DEV_GAMEPAD_RADIAL "input_device_gamepad_buttons_and_radial_deadzone"
#define TEST_CASE_INPUT_DEV_TAP_AND_SUBSTEP "input_device_tap_latch_and_substep_consume"

#define TEST_INPUT_DEADZONE (0.2f)
#define TEST_INPUT_TRIGGER_THRESH (0.1f)
#define TEST_INPUT_BELOW_DEADZONE (0.1f)
#define TEST_INPUT_ABOVE_DEADZONE (0.6f)
#define TEST_INPUT_MOUSE_X (100.0f)
#define TEST_INPUT_MOUSE_Y (200.0f)
#define TEST_INPUT_MOUSE_DX (10.0f)
#define TEST_INPUT_MOUSE_DY (-5.0f)
#define TEST_INPUT_WHEEL_Y (1.0f)
#define TEST_INPUT_TOLERANCE (0.01f)

#endif
