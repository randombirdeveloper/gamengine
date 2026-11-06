#include "game/test_fps_input.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_memory.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_types.h"
#include "game/fps_input.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_input_defs.h"
#include "input/input_binding_loader.h"

static void create_input_fixture(TestCaseContext *context, TestFpsGpuFixture *fixture, FpsGameModule *module)
{
    module->allocator = context->allocator;
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(fixture, context->allocator));
    module->vfs = &fixture->vfs;
    TEST_CHECK_OK(context, vfs_context_write_atomic(module->vfs, string_view_from_cstr(FPS_INPUT_SETTINGS_URI),
        (ByteSpan){(const uint8_t *)TEST_FPS_INPUT_CONFIG, sizeof(TEST_FPS_INPUT_CONFIG) - SIZE_ONE}));
    TEST_CHECK_OK(context, input_manager_create(context->allocator, NULL, string_view_empty(), &module->input_mgr));
    TEST_CHECK_OK(context, input_binding_loader_load_text(input_manager_action_map(module->input_mgr), string_view_from_cstr(TEST_FPS_INPUT_BINDINGS)));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &module->game));
}

static void destroy_input_fixture(TestCaseContext *context, TestFpsGpuFixture *fixture, FpsGameModule *module)
{
    TEST_CHECK_OK(context, fps_game_destroy(module->game));
    TEST_CHECK_OK(context, input_manager_destroy(module->input_mgr));
    test_fps_gpu_fixture_cleanup(fixture);
}

static void test_actions(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    FpsGameModule module = {0};
    create_input_fixture(context, &fixture, &module);
    module.game->weapons.active_slot = FPS_WEAPON_GLOCK;
    TEST_CHECK_OK(context, fps_input_initialize(&module));
    PlatformEvent event = {0};
    event.type = PLATFORM_EVENT_MOUSE_BUTTON_DOWN;
    event.data.mouse_button.button = PLATFORM_MOUSE_BUTTON_LEFT;
    input_manager_process_event(module.input_mgr, &event);
    FpsGameInput input = {0};
    TEST_CHECK_OK(context, fps_input_read(&module, TEST_FPS_INPUT_DELTA, &input));
    TEST_CHECK_TRUE(context, input.fire);
    input_manager_consume_step(module.input_mgr);
    TEST_CHECK_OK(context, fps_input_read(&module, TEST_FPS_INPUT_DELTA, &input));
    TEST_CHECK_FALSE(context, input.fire);
    InputBinding rebound = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_F, INPUT_AXIS_MAX};
    TEST_CHECK_OK(context, input_action_map_rebind_action(input_manager_action_map(module.input_mgr),
        string_view_from_cstr(TEST_FPS_INPUT_FIRE_NAME), &rebound));
    event.type = PLATFORM_EVENT_KEY_DOWN;
    event.data.key.scancode = PLATFORM_SCANCODE_F;
    input_manager_process_event(module.input_mgr, &event);
    TEST_CHECK_OK(context, fps_input_read(&module, TEST_FPS_INPUT_DELTA, &input));
    TEST_CHECK_TRUE(context, input.fire);
    TEST_CHECK_RESULT(context, fps_input_read(NULL, TEST_FPS_INPUT_DELTA, &input), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_input_read(&module, NAN, &input), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_input_apply(NULL, &input), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_input_initialize(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    event.type = PLATFORM_EVENT_KEY_DOWN;
    event.data.key.scancode = PLATFORM_SCANCODE_Q;
    input_manager_process_event(module.input_mgr, &event);
    TEST_CHECK_OK(context, fps_input_read(&module, TEST_FPS_INPUT_DELTA, &input));
    TEST_CHECK_TRUE(context, input.binoculars_toggle);
    input_manager_consume_step(module.input_mgr);
    TEST_CHECK_OK(context, fps_input_read(&module, TEST_FPS_INPUT_DELTA, &input));
    TEST_CHECK_FALSE(context, input.binoculars_toggle);
    destroy_input_fixture(context, &fixture, &module);
}

static EngineResult input_oom_operation(Allocator *allocator, void *user_data)
{
    FpsGameModule candidate = *(FpsGameModule *)user_data;
    candidate.allocator = allocator;
    return fps_input_initialize(&candidate);
}

static void test_application(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    FpsGameModule module = {0};
    create_input_fixture(context, &fixture, &module);
    TEST_CHECK_OK(context, fps_input_initialize(&module));
    PlatformEvent event = {0};
    event.type = PLATFORM_EVENT_KEY_DOWN;
    event.data.key.scancode = PLATFORM_SCANCODE_ESCAPE;
    input_manager_process_event(module.input_mgr, &event);
    TEST_CHECK_OK(context, fps_input_application(&module));
    TEST_CHECK_TRUE(context, module.game->is_paused);
    input_manager_consume_step(module.input_mgr);
    TEST_CHECK_OK(context, fps_input_application(&module));
    TEST_CHECK_TRUE(context, module.game->is_paused);
    event.data.key.scancode = PLATFORM_SCANCODE_R;
    input_manager_process_event(module.input_mgr, &event);
    TEST_CHECK_OK(context, fps_input_application(&module));
    TEST_CHECK_FALSE(context, module.game->is_paused);
    fixture_memory_run_oom_sweep(context, input_oom_operation, &module, TEST_GPU_FIXTURE_OOM_LIMIT);
    destroy_input_fixture(context, &fixture, &module);
}

void test_fps_input_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_INPUT_CASE, test_actions}, {TEST_FPS_INPUT_APPLICATION_CASE, test_application}};
    TestSuiteDesc suite = {TEST_FPS_INPUT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
