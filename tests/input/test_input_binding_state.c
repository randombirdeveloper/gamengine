#include "input/test_input_binding_state.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "input/input_binding_state.h"
#include "input/test_input_binding_state_defs.h"

static void test_states(TestCaseContext *context)
{
    InputDeviceState state = {0};
    TEST_CHECK_OK(context, input_device_state_init(&state, INPUT_DEADZONE_RADIAL_DEFAULT, INPUT_TRIGGER_THRESHOLD_DEFAULT));
    InputBinding binding = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_F, INPUT_AXIS_MAX};
    TEST_CHECK_FALSE(context, input_binding_state_down(&state, &binding));
    PlatformEvent event = {0};
    event.type = PLATFORM_EVENT_KEY_DOWN;
    event.data.key.scancode = PLATFORM_SCANCODE_F;
    input_device_state_process_event(&state, &event);
    TEST_CHECK_TRUE(context, input_binding_state_pressed(&state, &binding));
    TEST_CHECK_FLOAT_NEAR(context, input_binding_state_value(&state, &binding), INPUT_AXIS_MAX, FLOAT_ZERO);
    input_device_state_consume_step(&state);
    TEST_CHECK_FALSE(context, input_binding_state_pressed(&state, &binding));
    event.type = PLATFORM_EVENT_KEY_UP;
    input_device_state_process_event(&state, &event);
    TEST_CHECK_TRUE(context, input_binding_state_released(&state, &binding));
    binding = (InputBinding){INPUT_BINDING_MOUSE_BUTTON, U32_ZERO, PLATFORM_MOUSE_BUTTON_LEFT, INPUT_AXIS_MAX};
    TEST_CHECK_FALSE(context, input_binding_state_pressed(&state, &binding));
    binding = (InputBinding){INPUT_BINDING_GAMEPAD_BUTTON, U32_ZERO, PLATFORM_GAMEPAD_BUTTON_SOUTH, INPUT_AXIS_MAX};
    TEST_CHECK_FALSE(context, input_binding_state_down(&state, &binding));
    binding.type = INPUT_BINDING_GAMEPAD_AXIS;
    binding.code = PLATFORM_GAMEPAD_AXIS_LEFT_X;
    state.gamepads[INDEX_FIRST].connected = true;
    state.gamepads[INDEX_FIRST].filtered_axes[PLATFORM_GAMEPAD_AXIS_LEFT_X] = TEST_BINDING_AXIS_SAMPLE;
    TEST_CHECK_TRUE(context, input_binding_state_down(&state, &binding));
    TEST_CHECK_FALSE(context, input_binding_state_pressed(&state, &binding));
    TEST_CHECK_FALSE(context, input_binding_state_released(&state, &binding));
    TEST_CHECK_FLOAT_NEAR(context, input_binding_state_value(&state, &binding), TEST_BINDING_AXIS_SAMPLE, FLOAT_ZERO);
    TEST_CHECK_FALSE(context, input_binding_state_down(NULL, &binding));
    TEST_CHECK_FALSE(context, input_binding_state_pressed(&state, NULL));
    TEST_CHECK_FALSE(context, input_binding_state_released(NULL, NULL));
    TEST_CHECK_FLOAT_NEAR(context, input_binding_state_value(NULL, NULL), FLOAT_ZERO, FLOAT_ZERO);
    Vec3 value = input_binding_state_axis(NULL, NULL);
    TEST_CHECK_FLOAT_NEAR(context, value.x, FLOAT_ZERO, FLOAT_ZERO);
}

void test_input_binding_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_BINDING_STATE_CASE, test_states}};
    TestSuiteDesc suite = {TEST_BINDING_STATE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
