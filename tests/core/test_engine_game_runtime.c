#include "core/test_engine_game_runtime.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_game_runtime.h"
#include "core/game_module_loader_defs.h"
#include "core/test_engine_game_runtime_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "platform/backend_mock/mock_dynamic_library.h"

typedef struct MockGameInstance {
    Allocator *allocator;
    bool initialized;
    bool key_down_received;
    bool focus;
    bool snapshot_saved;
    uint32_t last_key;
    uint32_t update_count;
    uint32_t render_count;
} MockGameInstance;

static EngineResult mock_game_query(EngineGameModuleDescriptor *out_desc)
{
    if (out_desc == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_desc = (EngineGameModuleDescriptor){0};
    out_desc->struct_size = sizeof(EngineGameModuleDescriptor);
    out_desc->abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    out_desc->abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
    out_desc->module_id = "test_game";
    out_desc->game_version = "0.1.0";
    out_desc->required_engine_version = "0.1.0";
    out_desc->required_capabilities = GAME_MODULE_CAPABILITY_NONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_create(const EngineGameHostServices *services, void **out_instance)
{
    if (services == NULL || services->allocator == NULL || out_instance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockGameInstance *inst = NULL;
    EngineResult res = allocator_alloc_zeroed(services->allocator, sizeof(MockGameInstance),
        MEMORY_PTR_ALIGNMENT_BYTES, (void **)&inst);
    if (res != ENGINE_RESULT_OK) { return res; }
    inst->allocator = services->allocator;
    *out_instance = inst;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_init(void *instance)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->initialized = true;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_load_scene(void *instance, const char *scene_uri)
{
    return (instance != NULL && scene_uri != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_game_handle_event(void *instance, const EngineGameEvent *event)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->key_down_received = true;
    inst->last_key = event->code;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_fixed_update(void *instance, const EngineGameFrameContext *frame)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL || frame == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->update_count += U32_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_render_extract(void *instance, const EngineGameFrameContext *frame)
{
    (void)frame;
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_game_render(void *instance, const EngineGameFrameContext *frame)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL || frame == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->render_count += U32_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_resize(void *instance, uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_game_focus_changed(void *instance, bool has_focus)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->focus = has_focus;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_state(void *instance, const char *uri)
{
    return (instance != NULL && uri != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_game_query_cap(void *instance, EngineGameCapability cap, void *out_data, size_t out_size)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL || out_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (cap == ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE && out_size >= sizeof(bool)) {
        bool cap_val = true;
        memcpy(out_data, &cap_val, sizeof(bool));
        return ENGINE_RESULT_OK;
    }
    if (cap == ENGINE_GAME_CAPABILITY_SNAPSHOT && out_size >= sizeof(EngineGameSnapshotQuery)) {
        inst->snapshot_saved = true;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult mock_game_shutdown(void *instance)
{
    MockGameInstance *inst = (MockGameInstance *)instance;
    if (inst == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    inst->initialized = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_game_destroy(void *instance)
{
    if (instance == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    MockGameInstance *inst = (MockGameInstance *)instance;
    return allocator_free(inst->allocator, inst, sizeof(MockGameInstance));
}

static EngineResult mock_query_fn(const EngineGameModuleQuery *query, EngineGameModuleApi *out_api)
{
    if (query == NULL || out_api == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    out_api->struct_size = sizeof(EngineGameModuleApi);
    out_api->abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    out_api->abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
    out_api->module_id = "test_game";
    out_api->query = mock_game_query;
    out_api->create = mock_game_create;
    out_api->initialize = mock_game_init;
    out_api->load_scene = mock_game_load_scene;
    out_api->handle_event = mock_game_handle_event;
    out_api->fixed_update = mock_game_fixed_update;
    out_api->render_extract = mock_game_render_extract;
    out_api->render = mock_game_render;
    out_api->resize = mock_game_resize;
    out_api->focus_changed = mock_game_focus_changed;
    out_api->save_state = mock_game_state;
    out_api->load_state = mock_game_state;
    out_api->query_capability = mock_game_query_cap;
    out_api->shutdown = mock_game_shutdown;
    out_api->destroy = mock_game_destroy;
    return ENGINE_RESULT_OK;
}

static void test_lifecycle_and_static_bind(TestCaseContext *context)
{
    EngineGameRuntime *runtime = NULL;
    TEST_CHECK_OK(context, engine_game_runtime_create(context->allocator, &runtime));
    TEST_CHECK_NOT_NULL(context, runtime);
    TEST_CHECK_FALSE(context, engine_game_runtime_is_loaded(runtime));

    EngineGameModuleQuery query = {.struct_size = sizeof(query), .host_abi_major = GAME_MODULE_LOADER_ABI_MAJOR};
    EngineGameModuleApi api = {0};
    TEST_CHECK_OK(context, mock_query_fn(&query, &api));

    EngineGameHostServices services = {0};
    services.struct_size = sizeof(services);
    services.abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    services.allocator = context->allocator;

    TEST_CHECK_OK(context, engine_game_runtime_bind_api(runtime, &api, &services));
    TEST_CHECK_TRUE(context, engine_game_runtime_is_loaded(runtime));
    TEST_CHECK_TRUE(context, engine_game_runtime_wants_mouse_capture(runtime));
    TEST_CHECK_NOT_NULL(context, engine_game_runtime_descriptor(runtime));

    engine_game_runtime_focus_changed(runtime, false);
    engine_game_runtime_handle_key_down(runtime, 42U);

    TEST_CHECK_OK(context, engine_game_runtime_fixed_update(runtime, 0.016f));
    TEST_CHECK_OK(context, engine_game_runtime_render_extract(runtime, 0.016f));
    TEST_CHECK_OK(context, engine_game_runtime_render(runtime, 1ULL, 0.016f, 0.5f));
    TEST_CHECK_OK(context, engine_game_runtime_load_scene(runtime, "@scenes://test.scene"));
    TEST_CHECK_OK(context, engine_game_runtime_save_state(runtime, "@user://save.dat"));
    TEST_CHECK_OK(context, engine_game_runtime_load_state(runtime, "@user://save.dat"));
    TEST_CHECK_OK(context, engine_game_runtime_save_snapshot(runtime, string_view_from_cstr("snap.bmp"), 0U));

    TEST_CHECK_OK(context, engine_game_runtime_shutdown(runtime));
    TEST_CHECK_FALSE(context, engine_game_runtime_is_loaded(runtime));
    TEST_CHECK_OK(context, engine_game_runtime_destroy(runtime));
}

static void test_dynamic_module_mock_load(TestCaseContext *context)
{
    MockDynamicLibraryBackend backend = {0};
    TEST_CHECK_OK(context, mock_dynamic_library_init(&backend,
        TEST_GAME_RUNTIME_MOCK_MODULE_PATH, GAME_MODULE_LOADER_QUERY_SYMBOL, (DynamicLibraryFunction)mock_query_fn));
    DynamicLibraryVTable vtable = mock_dynamic_library_vtable();

    EngineGameRuntime *runtime = NULL;
    TEST_CHECK_OK(context, engine_game_runtime_create(context->allocator, &runtime));

    EngineGameHostServices services = {0};
    services.struct_size = sizeof(services);
    services.abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
    services.allocator = context->allocator;

    TEST_CHECK_OK(context, engine_game_runtime_load_module(runtime,
        TEST_GAME_RUNTIME_MOCK_MODULE_PATH, &vtable, &backend, &services));
    TEST_CHECK_TRUE(context, engine_game_runtime_is_loaded(runtime));
    TEST_CHECK_TRUE(context, engine_game_runtime_wants_mouse_capture(runtime));

    TEST_CHECK_OK(context, engine_game_runtime_destroy(runtime));
}

static void test_invalid_arguments_and_oom(TestCaseContext *context)
{
    EngineGameRuntime *runtime = NULL;
    TEST_CHECK_RESULT(context, engine_game_runtime_create(NULL, &runtime), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_game_runtime_create(context->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_game_runtime_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(context, engine_game_runtime_is_loaded(NULL));
    TEST_CHECK_FALSE(context, engine_game_runtime_wants_mouse_capture(NULL));
    TEST_CHECK_NULL(context, engine_game_runtime_descriptor(NULL));
    TEST_CHECK_OK(context, engine_game_runtime_fixed_update(NULL, 0.016f));
    TEST_CHECK_OK(context, engine_game_runtime_render_extract(NULL, 0.016f));
    TEST_CHECK_OK(context, engine_game_runtime_render(NULL, 0ULL, 0.016f, 0.0f));
    TEST_CHECK_RESULT(context, engine_game_runtime_load_scene(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_game_runtime_save_state(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_game_runtime_load_state(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_game_runtime_save_snapshot(NULL, string_view_empty(), 0U), ENGINE_RESULT_ERR_CORRUPT_STATE);

    engine_game_runtime_focus_changed(NULL, true);
    engine_game_runtime_handle_key_down(NULL, 0U);
}

void test_engine_game_runtime_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_GAME_RUNTIME_CASE_LIFECYCLE, test_lifecycle_and_static_bind},
        {TEST_GAME_RUNTIME_CASE_DYNAMIC, test_dynamic_module_mock_load},
        {TEST_GAME_RUNTIME_CASE_INVALID, test_invalid_arguments_and_oom}
    };
    TestSuiteDesc suite = {
        TEST_GAME_RUNTIME_SUITE_NAME,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
