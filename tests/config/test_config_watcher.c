#include "config/test_config_watcher.h"
#include "config/config_watcher.h"
#include "config/test_config_watcher_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/vfs_backend_mock.h"

typedef struct WatcherCallbackSpy {
    uint32_t call_count;
    uint32_t last_generation;
    int64_t observed_fps;
} WatcherCallbackSpy;

static void on_test_reload(
    void *user_data, StringView config_uri, const ConfigStore *updated_store, uint32_t reload_generation)
{
    WatcherCallbackSpy *spy = (WatcherCallbackSpy *)user_data;
    (void)config_uri;
    spy->call_count += U32_ONE;
    spy->last_generation = reload_generation;
    engine_result_ignore(
        config_store_get_int64(updated_store, string_view_from_cstr(TEST_CFG_WATCH_KEY_FPS), &spy->observed_fps));
}

static ByteSpan text_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult watcher_oom_op(Allocator *failing_alloc, void *user_data)
{
    const VfsContext *vfs = (const VfsContext *)user_data;
    const ConfigFieldSchema schema[] = {
        {TEST_CFG_WATCH_KEY_FPS, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_WATCH_FPS_MIN, TEST_CFG_WATCH_FPS_MAX}};
    ConfigWatcherDesc desc = {
        failing_alloc, vfs, string_view_from_cstr(TEST_CFG_WATCH_URI), schema, SIZE_ONE};
    ConfigWatcher *watcher = NULL;
    EngineResult st = config_watcher_create(&desc, &watcher);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return config_watcher_destroy(watcher);
}

static void test_hot_reload_timestamp_poll_and_callback(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    ConfigWatcher *watcher = NULL;
    WatcherCallbackSpy spy = {0};
    bool reloaded = false;
    int64_t fps = (int64_t)SIZE_ZERO;
    const ConfigFieldSchema schema[] = {
        {TEST_CFG_WATCH_KEY_FPS, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_WATCH_FPS_MIN, TEST_CFG_WATCH_FPS_MAX}};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_CFG_WATCH_FILE), text_span(TEST_CFG_WATCH_DOC_V1), TEST_CFG_WATCH_T1));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_CFG_WATCH_SCHEME),
                 TEST_CFG_WATCH_PRIO, vfs_backend_mock_as_backend(mock), true));

    ConfigWatcherDesc desc = {ctx->allocator, &vfs, string_view_from_cstr(TEST_CFG_WATCH_URI), schema, SIZE_ONE};
    TEST_CHECK_OK(ctx, config_watcher_create(&desc, &watcher));
    TEST_CHECK_OK(ctx, config_watcher_subscribe(watcher, (ConfigReloadCallback){on_test_reload, &spy}));

    TEST_CHECK_OK(ctx, config_watcher_poll(watcher, &reloaded));
    TEST_CHECK_FALSE(ctx, reloaded);

    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_CFG_WATCH_FILE), text_span(TEST_CFG_WATCH_DOC_V2), TEST_CFG_WATCH_T2));
    TEST_CHECK_OK(ctx, config_watcher_poll(watcher, &reloaded));
    TEST_CHECK_TRUE(ctx, reloaded);
    TEST_CHECK_U32_EQ(ctx, spy.call_count, U32_ONE);
    TEST_CHECK_I64_EQ(ctx, spy.observed_fps, TEST_CFG_WATCH_EXP_V2);
    TEST_CHECK_OK(
        ctx, config_store_get_int64(
                 config_watcher_active_store(watcher), string_view_from_cstr(TEST_CFG_WATCH_KEY_FPS), &fps));
    TEST_CHECK_I64_EQ(ctx, fps, TEST_CFG_WATCH_EXP_V2);

    TEST_CHECK_OK(ctx, config_watcher_destroy(watcher));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_preserve_valid_store_on_bad_reload_and_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    ConfigWatcher *watcher = NULL;
    bool reloaded = false;
    int64_t fps = (int64_t)SIZE_ZERO;
    const ConfigFieldSchema schema[] = {
        {TEST_CFG_WATCH_KEY_FPS, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_WATCH_FPS_MIN, TEST_CFG_WATCH_FPS_MAX}};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_CFG_WATCH_FILE), text_span(TEST_CFG_WATCH_DOC_V1), TEST_CFG_WATCH_T1));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_CFG_WATCH_SCHEME),
                 TEST_CFG_WATCH_PRIO, vfs_backend_mock_as_backend(mock), true));

    fixture_memory_run_oom_sweep(ctx, watcher_oom_op, &vfs, FIXTURE_OOM_DEFAULT_MAX_CALLS);

    ConfigWatcherDesc desc = {ctx->allocator, &vfs, string_view_from_cstr(TEST_CFG_WATCH_URI), schema, SIZE_ONE};
    TEST_CHECK_OK(ctx, config_watcher_create(&desc, &watcher));

    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_CFG_WATCH_FILE), text_span(TEST_CFG_WATCH_DOC_BAD), TEST_CFG_WATCH_T3));
    TEST_CHECK_RESULT(ctx, config_watcher_poll(watcher, &reloaded), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_FALSE(ctx, reloaded);
    TEST_CHECK_OK(
        ctx, config_store_get_int64(
                 config_watcher_active_store(watcher), string_view_from_cstr(TEST_CFG_WATCH_KEY_FPS), &fps));
    TEST_CHECK_I64_EQ(ctx, fps, TEST_CFG_WATCH_EXP_V1);

    TEST_CHECK_OK(ctx, config_watcher_destroy(watcher));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc k_cfg_watcher_cases[] = {
    {TEST_CASE_CFG_WATCH_HOT_RELOAD_AND_CALLBACK, test_hot_reload_timestamp_poll_and_callback},
    {TEST_CASE_CFG_WATCH_ROLLBACK_ON_INVALID_AND_OOM, test_preserve_valid_store_on_bad_reload_and_oom}};

void test_config_watcher_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_WATCH_SUITE_NAME;
    suite.cases = k_cfg_watcher_cases;
    suite.case_count = sizeof(k_cfg_watcher_cases) / sizeof(k_cfg_watcher_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
