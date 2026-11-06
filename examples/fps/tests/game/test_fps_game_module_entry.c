#include "game/test_fps_game_module_entry.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_bootstrap.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_entry.h"
#include "game/fps_game_module_entry_defs.h"
#include "game/test_fps_game_module_entry_defs.h"
#include "input/input_manager.h"
#include "platform/platform_window.h"

static void test_query_and_abi(TestCaseContext *context)
{
    EngineGameModuleQuery query = {0};
    EngineGameModuleApi api = {0};
    EngineGameModuleDescriptor desc = {0};
    TEST_CHECK_RESULT(context, fps_game_module_query(NULL, &api), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_module_query(&query, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    query.host_abi_major = FPS_ENTRY_ABI_MAJOR;
    query.host_abi_minor = FPS_ENTRY_ABI_MINOR;
    TEST_CHECK_OK(context, fps_game_module_query(&query, &api));
    TEST_CHECK_U32_EQ(context, api.abi_major, FPS_ENTRY_ABI_MAJOR);
    TEST_CHECK_TRUE(context, strcmp(api.module_id, FPS_ENTRY_MODULE_ID) == I32_ZERO);
    TEST_CHECK_TRUE(context, api.query != NULL);
    TEST_CHECK_TRUE(context, api.create != NULL);
    TEST_CHECK_TRUE(context, api.initialize != NULL);
    TEST_CHECK_TRUE(context, api.load_scene != NULL);
    TEST_CHECK_TRUE(context, api.handle_event != NULL);
    TEST_CHECK_TRUE(context, api.fixed_update != NULL);
    TEST_CHECK_TRUE(context, api.render_extract != NULL);
    TEST_CHECK_TRUE(context, api.render != NULL);
    TEST_CHECK_TRUE(context, api.resize != NULL);
    TEST_CHECK_TRUE(context, api.focus_changed != NULL);
    TEST_CHECK_TRUE(context, api.save_state != NULL);
    TEST_CHECK_TRUE(context, api.load_state != NULL);
    TEST_CHECK_TRUE(context, api.query_capability != NULL);
    TEST_CHECK_TRUE(context, api.shutdown != NULL);
    TEST_CHECK_TRUE(context, api.destroy != NULL);

    TEST_CHECK_OK(context, api.query(&desc));
    TEST_CHECK_U32_EQ(context, desc.abi_major, FPS_ENTRY_ABI_MAJOR);
    TEST_CHECK_TRUE(context, strcmp(desc.module_id, FPS_ENTRY_MODULE_ID) == I32_ZERO);
}

static void test_lifecycle_and_caps(TestCaseContext *context)
{
    EngineGameModuleQuery query = {.host_abi_major = FPS_ENTRY_ABI_MAJOR};
    EngineGameModuleApi api = {0};
    TEST_CHECK_OK(context, fps_game_module_query(&query, &api));

    PlatformWindow window = {0};
    EngineBootstrap bootstrap = {0};
    TEST_CHECK_OK(context, engine_bootstrap_init(&bootstrap, context->allocator, true));

    EngineGameHostServices services = {0};
    services.struct_size = sizeof(EngineGameHostServices);
    services.abi_major = FPS_ENTRY_ABI_MAJOR;
    services.allocator = context->allocator;
    services.window = &window;
    services.input_mgr = NULL;
    services.vfs = &bootstrap.vfs;
    services.i18n = bootstrap.i18n;
    services.is_headless = true;

    void *instance = NULL;
    TEST_CHECK_OK(context, api.create(&services, &instance));
    TEST_CHECK_NOT_NULL(context, instance);

    TEST_CHECK_OK(context, api.initialize(instance));
    TEST_CHECK_OK(context, api.focus_changed(instance, false));
    TEST_CHECK_OK(context, api.focus_changed(instance, true));

    bool mouse_cap = true;
    TEST_CHECK_OK(context, api.query_capability(instance, ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE, &mouse_cap, sizeof(mouse_cap)));

    EngineGameFrameContext frame = {0};
    frame.fixed_delta_seconds = 0.016f;
    frame.frame_delta_seconds = 0.016f;
    TEST_CHECK_OK(context, api.fixed_update(instance, &frame));
    TEST_CHECK_OK(context, api.render_extract(instance, &frame));
    TEST_CHECK_OK(context, api.resize(instance, 800U, 600U));
    TEST_CHECK_OK(context, api.save_state(instance, "@user://save.dat"));
    TEST_CHECK_OK(context, api.load_state(instance, "@user://save.dat"));
    TEST_CHECK_OK(context, api.shutdown(instance));
    TEST_CHECK_OK(context, api.destroy(instance));
    TEST_CHECK_OK(context, engine_bootstrap_cleanup(&bootstrap));
}

static void test_invalid_arguments(TestCaseContext *context)
{
    EngineGameModuleQuery query = {.host_abi_major = FPS_ENTRY_ABI_MAJOR};
    EngineGameModuleApi api = {0};
    TEST_CHECK_OK(context, fps_game_module_query(&query, &api));

    void *dummy = NULL;
    TEST_CHECK_RESULT(context, api.query(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.create(NULL, &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.initialize(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.load_scene(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.handle_event(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.fixed_update(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.render_extract(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.render(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.resize(NULL, U32_ZERO, U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.focus_changed(NULL, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.save_state(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.load_state(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.query_capability(NULL, ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE, NULL, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.shutdown(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, api.destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_cases[] = {
    {TEST_FPS_ENTRY_CASE_QUERY, test_query_and_abi},
    {TEST_FPS_ENTRY_CASE_LIFECYCLE, test_lifecycle_and_caps},
    {TEST_FPS_ENTRY_CASE_INVALID, test_invalid_arguments}
};

void test_fps_game_module_entry_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_ENTRY_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
