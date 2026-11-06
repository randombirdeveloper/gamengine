#include "game/test_fps_control_bindings.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_control_bindings.h"
#include "game/fps_input_defs.h"
#include "game/test_fps_control_bindings_defs.h"
#include "input/input_action_map.h"
#include "vfs/vfs_backend_mock.h"

static EngineResult create_map(Allocator *allocator, InputActionMap **out_map)
{
    EngineResult status = input_action_map_create(allocator, out_map);
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < fps_control_bindings_count(); index += U32_ONE) {
        InputBinding binding = {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A + index, INPUT_AXIS_MAX};
        status = input_action_map_bind_action(*out_map, fps_control_bindings_action_name(index), &binding, NULL);
    }
    return status;
}

static void test_flow(TestCaseContext *ctx)
{
    InputActionMap *map = NULL;
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, create_map(ctx->allocator, &map));
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_CONTROLS_USER_SCHEME),
        TEST_FPS_CONTROLS_PRIORITY, vfs_backend_mock_as_backend(mock), true));
    TEST_CHECK_OK(ctx, fps_control_bindings_save_user(map, &vfs));
    InputBinding changed = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_F12, INPUT_AXIS_MAX};
    TEST_CHECK_OK(ctx, fps_control_bindings_rebind(map, FPS_INPUT_FORWARD, &changed));
    TEST_CHECK_OK(ctx, fps_control_bindings_load_user(map, &vfs, ctx->allocator));
    InputActionDesc action = {0};
    TEST_CHECK_OK(ctx, input_action_map_find_action(map, fps_control_bindings_action_name(FPS_INPUT_FORWARD), &action));
    TEST_CHECK_U32_EQ(ctx, action.bindings[INDEX_FIRST].code, PLATFORM_SCANCODE_A);
    InputDeviceState state = {0};
    state.pressed_mouse_buttons[PLATFORM_MOUSE_BUTTON_RIGHT] = INPUT_KEY_STATE_DOWN;
    InputBinding captured = {0};
    TEST_CHECK_TRUE(ctx, fps_control_bindings_capture(&state, &captured));
    TEST_CHECK_U32_EQ(ctx, captured.type, INPUT_BINDING_MOUSE_BUTTON);
    TEST_CHECK_U32_EQ(ctx, captured.code, PLATFORM_MOUSE_BUTTON_RIGHT);
    TEST_CHECK_OK(ctx, input_action_map_destroy(map));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_guards(TestCaseContext *ctx)
{
    InputBinding binding = {0};
    TEST_CHECK_RESULT(ctx, fps_control_bindings_rebind(NULL, U32_ZERO, &binding), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_control_bindings_save_user(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_control_bindings_load_user(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, fps_control_bindings_capture(NULL, &binding));
    TEST_CHECK_TRUE(ctx, string_view_is_empty(fps_control_bindings_action_name(fps_control_bindings_count())));
}

void test_fps_control_bindings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_CONTROLS_CASE_FLOW, test_flow}, {TEST_FPS_CONTROLS_CASE_GUARDS, test_guards}};
    TestSuiteDesc suite = {TEST_FPS_CONTROLS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
