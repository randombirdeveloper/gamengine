#include "input/test_input_action_map.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "input/input_action_map.h"
#include "input/input_defs.h"
#include "input/input_device_state.h"
#include "input/test_input_action_map_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

static void test_actions_pressed_down_released(TestCaseContext *ctx)
{
    InputActionMap *map = NULL;
    InputDeviceState state = {0};
    InputBinding jump_bind = {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_SPACE, INPUT_AXIS_MAX};
    StringId jump_id = U32_ZERO;
    PlatformEvent ev = {0};

    TEST_CHECK_OK(ctx, input_action_map_create(ctx->allocator, &map));
    TEST_CHECK_OK(ctx, input_device_state_init(&state, INPUT_DEADZONE_RADIAL_DEFAULT, INPUT_TRIGGER_THRESHOLD_DEFAULT));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_action(map, string_view_from_cstr(TEST_INPUT_ACTION_JUMP), &jump_bind, &jump_id));

    TEST_CHECK_FALSE(ctx, input_action_map_is_action_down(map, &state, jump_id));
    TEST_CHECK_FALSE(ctx, input_action_map_is_action_pressed(map, &state, jump_id));

    ev.type = PLATFORM_EVENT_KEY_DOWN;
    ev.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    input_device_state_process_event(&state, &ev);

    TEST_CHECK_TRUE(ctx, input_action_map_is_action_down(map, &state, jump_id));
    TEST_CHECK_TRUE(ctx, input_action_map_is_action_pressed(map, &state, jump_id));

    input_device_state_new_frame(&state);
    TEST_CHECK_TRUE(ctx, input_action_map_is_action_down(map, &state, jump_id));
    TEST_CHECK_FALSE(ctx, input_action_map_is_action_pressed(map, &state, jump_id));

    ev.type = PLATFORM_EVENT_KEY_UP;
    input_device_state_process_event(&state, &ev);
    TEST_CHECK_FALSE(ctx, input_action_map_is_action_down(map, &state, jump_id));
    TEST_CHECK_TRUE(ctx, input_action_map_is_action_released(map, &state, jump_id));

    TEST_CHECK_OK(ctx, input_action_map_destroy(map));
}

static void test_axes_1d_2d_3d_evaluation(TestCaseContext *ctx)
{
    InputActionMap *map = NULL;
    InputDeviceState state = {0};
    StringId id_1d = U32_ZERO;
    StringId id_2d = U32_ZERO;
    StringId id_3d = U32_ZERO;
    Axis1DDesc d1 = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX}};
    Axis2DDesc d2 = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_D, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX}};
    Axis3DDesc d3 = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_D, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_E, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_Q, INPUT_AXIS_MAX}};
    PlatformEvent ev = {0};
    float val_1d = 0.0f;
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 0.0f;

    TEST_CHECK_OK(ctx, input_action_map_create(ctx->allocator, &map));
    TEST_CHECK_OK(ctx, input_device_state_init(&state, INPUT_DEADZONE_RADIAL_DEFAULT, INPUT_TRIGGER_THRESHOLD_DEFAULT));

    TEST_CHECK_OK(ctx, input_action_map_bind_axis_1d(map, string_view_from_cstr(TEST_INPUT_AXIS_THROTTLE), &d1, &id_1d));
    TEST_CHECK_OK(ctx, input_action_map_bind_axis_2d(map, string_view_from_cstr(TEST_INPUT_AXIS_MOVE_2D), &d2, &id_2d));
    TEST_CHECK_OK(ctx, input_action_map_bind_axis_3d(map, string_view_from_cstr(TEST_INPUT_AXIS_MOVE_3D), &d3, &id_3d));

    ev.type = PLATFORM_EVENT_KEY_DOWN;
    ev.data.key.scancode = PLATFORM_SCANCODE_W;
    input_device_state_process_event(&state, &ev);

    val_1d = input_action_map_evaluate_axis_1d(map, &state, id_1d);
    TEST_CHECK_TRUE(ctx, val_1d == INPUT_AXIS_MAX);

    input_action_map_evaluate_axis_2d(map, &state, id_2d, &ax, &ay);
    TEST_CHECK_TRUE(ctx, ax == INPUT_AXIS_ZERO);
    TEST_CHECK_TRUE(ctx, ay == INPUT_AXIS_MAX);

    ev.data.key.scancode = PLATFORM_SCANCODE_D;
    input_device_state_process_event(&state, &ev);
    input_action_map_evaluate_axis_2d(map, &state, id_2d, &ax, &ay);
    TEST_CHECK_TRUE(ctx, ax >= (TEST_INPUT_MAP_DIAG_NORM - TEST_INPUT_MAP_TOLERANCE));
    TEST_CHECK_TRUE(ctx, ay >= (TEST_INPUT_MAP_DIAG_NORM - TEST_INPUT_MAP_TOLERANCE));

    ev.data.key.scancode = PLATFORM_SCANCODE_E;
    input_device_state_process_event(&state, &ev);
    input_action_map_evaluate_axis_3d(map, &state, id_3d, &ax, &ay, &az);
    TEST_CHECK_TRUE(ctx, az > INPUT_AXIS_ZERO);

    TEST_CHECK_OK(ctx, input_action_map_destroy(map));
}

static const TestCaseDesc k_input_map_cases[] = {
    {TEST_CASE_INPUT_MAP_ACTIONS, test_actions_pressed_down_released},
    {TEST_CASE_INPUT_MAP_AXES, test_axes_1d_2d_3d_evaluation}};

void test_input_action_map_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_INPUT_MAP_SUITE_NAME;
    suite.cases = k_input_map_cases;
    suite.case_count = sizeof(k_input_map_cases) / sizeof(k_input_map_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
