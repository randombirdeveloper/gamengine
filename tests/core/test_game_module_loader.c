#include "core/test_game_module_loader.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "core/game_module_loader.h"
#include "core/game_module_loader_defs.h"
#include "core/test_game_module_loader_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_mock/mock_dynamic_library.h"

static EngineResult module_query(EngineGameModuleDescriptor *out_desc)
{
    if (out_desc == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_desc = (EngineGameModuleDescriptor){0};
    out_desc->struct_size = sizeof(EngineGameModuleDescriptor);
    out_desc->abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    out_desc->abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
    out_desc->module_id = TEST_GAME_MODULE_ID;
    out_desc->game_version = TEST_GAME_MODULE_VERSION;
    out_desc->required_engine_version = TEST_GAME_MODULE_ENGINE_VERSION;
    out_desc->required_capabilities = GAME_MODULE_CAPABILITY_NONE;
    return ENGINE_RESULT_OK;
}

static EngineResult module_create(const EngineGameHostServices *services, void **out_instance)
{
    (void)services;
    if (out_instance == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_instance = out_instance;
    return ENGINE_RESULT_OK;
}

static EngineResult module_instance(void *instance)
{
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_load_scene(void *instance, const char *uri)
{
    return (instance != NULL && uri != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_event(void *instance, const EngineGameEvent *event)
{
    return (instance != NULL && event != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_frame(void *instance, const EngineGameFrameContext *frame)
{
    return (instance != NULL && frame != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_resize(void *instance, uint32_t width, uint32_t height)
{
    return (instance != NULL && width != U32_ZERO && height != U32_ZERO) ?
        ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_focus(void *instance, bool has_focus)
{
    (void)has_focus;
    return module_instance(instance);
}

static EngineResult module_state(void *instance, const char *uri)
{
    return (instance != NULL && uri != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult module_capability(
    void *instance, EngineGameCapability capability, void *out_data, size_t out_size)
{
    (void)capability;
    return (instance != NULL && out_data != NULL && out_size != SIZE_ZERO) ?
        ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult valid_query(
    const EngineGameModuleQuery *query,
    EngineGameModuleApi *out_api)
{
    if (query == NULL || out_api == NULL ||
        query->host_abi_major != GAME_MODULE_LOADER_ABI_MAJOR) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_api = (EngineGameModuleApi){0};
    out_api->struct_size = sizeof(EngineGameModuleApi);
    out_api->abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    out_api->abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
    out_api->module_id = TEST_GAME_MODULE_ID;
    out_api->query = module_query;
    out_api->create = module_create;
    out_api->initialize = module_instance;
    out_api->load_scene = module_load_scene;
    out_api->handle_event = module_event;
    out_api->fixed_update = module_frame;
    out_api->render_extract = module_frame;
    out_api->render = module_frame;
    out_api->resize = module_resize;
    out_api->focus_changed = module_focus;
    out_api->save_state = module_state;
    out_api->load_state = module_state;
    out_api->query_capability = module_capability;
    out_api->shutdown = module_instance;
    out_api->destroy = module_instance;
    return ENGINE_RESULT_OK;
}

static EngineResult invalid_query(
    const EngineGameModuleQuery *query,
    EngineGameModuleApi *out_api)
{
    if (query == NULL || out_api == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_api = (EngineGameModuleApi){0};
    return ENGINE_RESULT_OK;
}

static DynamicLibraryFunction convert_query(EngineGameModuleQueryFunction query)
{
    union {
        EngineGameModuleQueryFunction query_function;
        DynamicLibraryFunction dynamic_function;
    } conversion = {.query_function = query};
    return conversion.dynamic_function;
}

static void test_loads_valid_abi_and_closes(TestCaseContext *ctx)
{
    MockDynamicLibraryBackend backend = {0};
    DynamicLibraryVTable vtable = mock_dynamic_library_vtable();
    GameModuleLoader loader = {0};
    TEST_CHECK_OK(ctx, mock_dynamic_library_init(&backend,
        TEST_GAME_MODULE_LOADER_PATH, GAME_MODULE_LOADER_QUERY_SYMBOL,
        convert_query(valid_query)));
    TEST_CHECK_OK(ctx, game_module_loader_open(&loader, &vtable,
        &backend, TEST_GAME_MODULE_LOADER_PATH));
    TEST_CHECK_TRUE(ctx, game_module_loader_api(&loader) != NULL);
    TEST_CHECK_TRUE(ctx, game_module_loader_api(&loader)->abi_major ==
        GAME_MODULE_LOADER_ABI_MAJOR);
    TEST_CHECK_TRUE(ctx, game_module_loader_descriptor(&loader) != NULL);
    TEST_CHECK_TRUE(ctx, game_module_loader_descriptor(&loader)->abi_major ==
        GAME_MODULE_LOADER_ABI_MAJOR);
    TEST_CHECK_OK(ctx, game_module_loader_close(&loader));
    TEST_CHECK_TRUE(ctx, game_module_loader_api(&loader) == NULL);
    TEST_CHECK_TRUE(ctx, game_module_loader_descriptor(&loader) == NULL);
}

static void test_rejects_incomplete_abi(TestCaseContext *ctx)
{
    MockDynamicLibraryBackend backend = {0};
    DynamicLibraryVTable vtable = mock_dynamic_library_vtable();
    GameModuleLoader loader = {0};
    TEST_CHECK_OK(ctx, mock_dynamic_library_init(&backend,
        TEST_GAME_MODULE_LOADER_PATH, GAME_MODULE_LOADER_QUERY_SYMBOL,
        convert_query(invalid_query)));
    TEST_CHECK_RESULT(ctx, game_module_loader_open(&loader, &vtable,
        &backend, TEST_GAME_MODULE_LOADER_PATH), ENGINE_RESULT_ERR_CORRUPT_STATE);
    TEST_CHECK_FALSE(ctx, loader.is_loaded);
    TEST_CHECK_U32_EQ(ctx, backend.close_count, U32_ONE);
}

static const TestCaseDesc k_cases[] = {
    {TEST_GAME_MODULE_LOADER_SUCCESS, test_loads_valid_abi_and_closes},
    {TEST_GAME_MODULE_LOADER_REJECTION, test_rejects_incomplete_abi}
};

void test_game_module_loader_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_GAME_MODULE_LOADER_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
