#include "input/test_input_device_state.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "input/input_defs.h"
#include "input/input_device_state.h"
#include "input/test_input_device_state_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

static void test_keyboard_and_mouse_edges(TestCaseContext *ctx)
{
    InputDeviceState state = {0};
    PlatformEvent ev = {0};
    float mx = 0.0f;
    float my = 0.0f;
    float mdx = 0.0f;
    float mdy = 0.0f;
    float mwy = 0.0f;

    TEST_CHECK_OK(ctx, input_device_state_init(&state, TEST_INPUT_DEADZONE, TEST_INPUT_TRIGGER_THRESH));

    ev.type = PLATFORM_EVENT_KEY_DOWN;
    ev.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    input_device_state_process_event(&state, &ev);

    TEST_CHECK_TRUE(ctx, input_device_is_key_down(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_TRUE(ctx, input_device_is_key_pressed(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_FALSE(ctx, input_device_is_key_released(&state, PLATFORM_SCANCODE_SPACE));

    input_device_state_new_frame(&state);
    TEST_CHECK_TRUE(ctx, input_device_is_key_down(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_FALSE(ctx, input_device_is_key_pressed(&state, PLATFORM_SCANCODE_SPACE));

    ev.type = PLATFORM_EVENT_KEY_UP;
    input_device_state_process_event(&state, &ev);
    TEST_CHECK_FALSE(ctx, input_device_is_key_down(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_TRUE(ctx, input_device_is_key_released(&state, PLATFORM_SCANCODE_SPACE));

    ev.type = PLATFORM_EVENT_MOUSE_MOTION;
    ev.data.mouse_motion.x = TEST_INPUT_MOUSE_X;
    ev.data.mouse_motion.y = TEST_INPUT_MOUSE_Y;
    ev.data.mouse_motion.dx = TEST_INPUT_MOUSE_DX;
    ev.data.mouse_motion.dy = TEST_INPUT_MOUSE_DY;
    input_device_state_process_event(&state, &ev);

    ev.type = PLATFORM_EVENT_MOUSE_WHEEL;
    ev.data.mouse_wheel.wheel_x = INPUT_AXIS_ZERO;
    ev.data.mouse_wheel.wheel_y = TEST_INPUT_WHEEL_Y;
    input_device_state_process_event(&state, &ev);

    input_device_get_mouse_position(&state, &mx, &my);
    input_device_get_mouse_delta(&state, &mdx, &mdy);
    input_device_get_mouse_wheel(&state, &mx, &mwy);

    TEST_CHECK_TRUE(ctx, mdx == TEST_INPUT_MOUSE_DX);
    TEST_CHECK_TRUE(ctx, mdy == TEST_INPUT_MOUSE_DY);
    TEST_CHECK_TRUE(ctx, mwy == TEST_INPUT_WHEEL_Y);

    ev.type = PLATFORM_EVENT_WINDOW_FOCUS_LOST;
    input_device_state_process_event(&state, &ev);
    TEST_CHECK_FALSE(ctx, input_device_is_key_down(&state, PLATFORM_SCANCODE_SPACE));
}

static void test_gamepad_buttons_and_radial_deadzone(TestCaseContext *ctx)
{
    InputDeviceState state = {0};
    PlatformEvent ev = {0};
    float filtered = 0.0f;

    TEST_CHECK_OK(ctx, input_device_state_init(&state, TEST_INPUT_DEADZONE, TEST_INPUT_TRIGGER_THRESH));

    ev.type = PLATFORM_EVENT_GAMEPAD_ADDED;
    ev.data.gamepad.slot = U32_ZERO;
    input_device_state_process_event(&state, &ev);
    TEST_CHECK_TRUE(ctx, input_device_is_gamepad_connected(&state, U32_ZERO));

    ev.type = PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN;
    ev.data.gamepad.button = PLATFORM_GAMEPAD_BUTTON_SOUTH;
    input_device_state_process_event(&state, &ev);
    TEST_CHECK_TRUE(ctx, input_device_is_gamepad_button_down(&state, U32_ZERO, PLATFORM_GAMEPAD_BUTTON_SOUTH));
    TEST_CHECK_TRUE(ctx, input_device_is_gamepad_button_pressed(&state, U32_ZERO, PLATFORM_GAMEPAD_BUTTON_SOUTH));

    ev.type = PLATFORM_EVENT_GAMEPAD_AXIS_MOTION;
    ev.data.gamepad.axis = PLATFORM_GAMEPAD_AXIS_LEFT_X;
    ev.data.gamepad.axis_value = TEST_INPUT_BELOW_DEADZONE;
    input_device_state_process_event(&state, &ev);
    filtered = input_device_get_gamepad_axis(&state, U32_ZERO, PLATFORM_GAMEPAD_AXIS_LEFT_X);
    TEST_CHECK_TRUE(ctx, filtered == INPUT_AXIS_ZERO);

    ev.data.gamepad.axis_value = TEST_INPUT_ABOVE_DEADZONE;
    input_device_state_process_event(&state, &ev);
    filtered = input_device_get_gamepad_axis(&state, U32_ZERO, PLATFORM_GAMEPAD_AXIS_LEFT_X);
    TEST_CHECK_TRUE(ctx, filtered > INPUT_AXIS_ZERO);
}

static void test_tap_latch_and_substep_consume(TestCaseContext *ctx)
{
    InputDeviceState state = {0};
    PlatformEvent ev_down = {0};
    PlatformEvent ev_up = {0};
    PlatformEvent ev_move = {0};
    float mdx = 0.0f;
    float mdy = 0.0f;

    TEST_CHECK_OK(ctx, input_device_state_init(&state, TEST_INPUT_DEADZONE, TEST_INPUT_TRIGGER_THRESH));

    ev_down.type = PLATFORM_EVENT_KEY_DOWN;
    ev_down.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    input_device_state_process_event(&state, &ev_down);

    ev_up.type = PLATFORM_EVENT_KEY_UP;
    ev_up.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    input_device_state_process_event(&state, &ev_up);

    ev_move.type = PLATFORM_EVENT_MOUSE_MOTION;
    ev_move.data.mouse_motion.dx = TEST_INPUT_MOUSE_DX;
    ev_move.data.mouse_motion.dy = TEST_INPUT_MOUSE_DY;
    input_device_state_process_event(&state, &ev_move);

    TEST_CHECK_FALSE(ctx, input_device_is_key_down(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_TRUE(ctx, input_device_is_key_pressed(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_TRUE(ctx, input_device_is_key_released(&state, PLATFORM_SCANCODE_SPACE));

    input_device_get_mouse_delta(&state, &mdx, &mdy);
    TEST_CHECK_TRUE(ctx, mdx == TEST_INPUT_MOUSE_DX);

    input_device_state_consume_step(&state);

    TEST_CHECK_FALSE(ctx, input_device_is_key_pressed(&state, PLATFORM_SCANCODE_SPACE));
    TEST_CHECK_FALSE(ctx, input_device_is_key_released(&state, PLATFORM_SCANCODE_SPACE));
    input_device_get_mouse_delta(&state, &mdx, &mdy);
    TEST_CHECK_TRUE(ctx, mdx == 0.0f);
    TEST_CHECK_TRUE(ctx, mdy == 0.0f);
}

static const TestCaseDesc k_input_dev_cases[] = {
    {TEST_CASE_INPUT_DEV_KEYBOARD_MOUSE, test_keyboard_and_mouse_edges},
    {TEST_CASE_INPUT_DEV_GAMEPAD_RADIAL, test_gamepad_buttons_and_radial_deadzone},
    {TEST_CASE_INPUT_DEV_TAP_AND_SUBSTEP, test_tap_latch_and_substep_consume}};

void test_input_device_state_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_INPUT_DEV_SUITE_NAME;
    suite.cases = k_input_dev_cases;
    suite.case_count = sizeof(k_input_dev_cases) / sizeof(k_input_dev_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
