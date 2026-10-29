#include "assets/test_asset_hot_reload_watcher.h"
#include <string.h>
#include "assets/asset_hot_reload_watcher.h"
#include "assets/loader_raw_binary.h"
#include "assets/test_asset_hot_reload_watcher_defs.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "framework/test_assertions.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static void test_hot_reload_watcher_guards_fn(TestCaseContext *ctx)
{
    AssetHotReloadWatcher *watcher = NULL;
    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_create(NULL, NULL, NULL, TEST_HOT_RELOAD_CAP_FOUR, &watcher), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_watch(NULL, TEST_HOT_RELOAD_DUMMY_ID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_unwatch(NULL, TEST_HOT_RELOAD_DUMMY_ID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_poll(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_SIZE_EQ(ctx, asset_hot_reload_watcher_count(NULL), TEST_HOT_RELOAD_COUNT_ZERO);
}

static void test_hot_reload_watcher_lifecycle_fn(TestCaseContext *ctx)
{
    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, TEST_HOT_RELOAD_CAP_FOUR, &manifest));
    AssetRegistry registry;
    TEST_CHECK_OK(ctx, asset_registry_create(ctx->allocator, &vfs, &manifest, TEST_HOT_RELOAD_CAP_FOUR, &registry));

    AssetHotReloadWatcher *watcher = NULL;
    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_create(ctx->allocator, &registry, &vfs, TEST_HOT_RELOAD_CAP_FOUR, &watcher));
    TEST_CHECK_NOT_NULL(ctx, watcher);
    TEST_CHECK_SIZE_EQ(ctx, asset_hot_reload_watcher_count(watcher), TEST_HOT_RELOAD_COUNT_ZERO);

    AssetId id = hash_fnv1a64_string_view(string_view_from_cstr(TEST_HOT_RELOAD_NAME_HERO));
    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_watch(watcher, id));
    TEST_CHECK_SIZE_EQ(ctx, asset_hot_reload_watcher_count(watcher), TEST_HOT_RELOAD_COUNT_ONE);

    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_watch(watcher, id));
    TEST_CHECK_SIZE_EQ(ctx, asset_hot_reload_watcher_count(watcher), TEST_HOT_RELOAD_COUNT_ONE);

    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_unwatch(watcher, id));
    TEST_CHECK_SIZE_EQ(ctx, asset_hot_reload_watcher_count(watcher), TEST_HOT_RELOAD_COUNT_ZERO);

    TEST_CHECK_RESULT(ctx, asset_hot_reload_watcher_unwatch(watcher, id), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_destroy(watcher));
    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_hot_reload_watcher_poll_fn(TestCaseContext *ctx)
{
    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_HOT_RELOAD_SCHEME), TEST_HOT_RELOAD_PRIORITY_ZERO, vfs_backend_mock_as_backend(mock), true));

    uint8_t raw_a[TEST_HOT_RELOAD_RAW_LEN] = {
        TEST_HOT_RELOAD_BYTE_A, TEST_HOT_RELOAD_BYTE_A,
        TEST_HOT_RELOAD_BYTE_A, TEST_HOT_RELOAD_BYTE_A
    };
    ByteSpan span_a = { raw_a, TEST_HOT_RELOAD_RAW_LEN };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr(TEST_HOT_RELOAD_FILE_HERO), span_a, TEST_HOT_RELOAD_TIMESTAMP_1));

    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, TEST_HOT_RELOAD_CAP_FOUR, &manifest));
    AssetId hero_id = hash_fnv1a64_string_view(string_view_from_cstr(TEST_HOT_RELOAD_NAME_HERO));
    AssetManifestRecord rec = {
        .asset_id = hero_id,
        .asset_type = ASSET_TYPE_RAW_BINARY,
        .logical_name_length = strlen(TEST_HOT_RELOAD_NAME_HERO),
        .uri_length = strlen(TEST_HOT_RELOAD_URI_HERO)
    };
    asset_string_copy(rec.logical_name, sizeof(rec.logical_name), TEST_HOT_RELOAD_NAME_HERO, rec.logical_name_length);
    asset_string_copy(rec.uri, sizeof(rec.uri), TEST_HOT_RELOAD_URI_HERO, rec.uri_length);
    TEST_CHECK_OK(ctx, asset_manifest_add_record(&manifest, &rec));

    AssetRegistry registry;
    TEST_CHECK_OK(ctx, asset_registry_create(ctx->allocator, &vfs, &manifest, TEST_HOT_RELOAD_CAP_FOUR, &registry));

    AssetLoaderVTable raw_vtable;
    TEST_CHECK_OK(ctx, loader_raw_binary_create_vtable(&raw_vtable));
    TEST_CHECK_OK(ctx, asset_registry_register_loader(&registry, &raw_vtable));

    AssetHandle handle = ASSET_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, asset_registry_acquire_by_id(&registry, hero_id, &handle));

    AssetHotReloadWatcher *watcher = NULL;
    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_create(ctx->allocator, &registry, &vfs, TEST_HOT_RELOAD_CAP_FOUR, &watcher));
    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_watch(watcher, hero_id));

    size_t reloaded = TEST_HOT_RELOAD_COUNT_ZERO;
    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_poll(watcher, &reloaded));
    TEST_CHECK_SIZE_EQ(ctx, reloaded, TEST_HOT_RELOAD_COUNT_ZERO);

    uint8_t raw_b[TEST_HOT_RELOAD_RAW_LEN] = {
        TEST_HOT_RELOAD_BYTE_B, TEST_HOT_RELOAD_BYTE_B,
        TEST_HOT_RELOAD_BYTE_B, TEST_HOT_RELOAD_BYTE_B
    };
    ByteSpan span_b = { raw_b, TEST_HOT_RELOAD_RAW_LEN };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr(TEST_HOT_RELOAD_FILE_HERO), span_b, TEST_HOT_RELOAD_TIMESTAMP_2));

    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_poll(watcher, &reloaded));
    TEST_CHECK_SIZE_EQ(ctx, reloaded, TEST_HOT_RELOAD_COUNT_ONE);

    void *data = NULL;
    TEST_CHECK_OK(ctx, asset_registry_get_data(&registry, handle, &data));
    TEST_CHECK_NOT_NULL(ctx, data);
    AssetRawBinary *raw_obj = (AssetRawBinary *)data;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)raw_obj->bytes[INDEX_FIRST], (uint32_t)TEST_HOT_RELOAD_BYTE_B);

    TEST_CHECK_OK(ctx, asset_hot_reload_watcher_destroy(watcher));
    TEST_CHECK_OK(ctx, asset_registry_release(&registry, handle));
    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc k_hot_reload_cases[] = {
    {TEST_ASSET_HOT_RELOAD_CASE_GUARDS, test_hot_reload_watcher_guards_fn},
    {TEST_ASSET_HOT_RELOAD_CASE_LIFECYCLE, test_hot_reload_watcher_lifecycle_fn},
    {TEST_ASSET_HOT_RELOAD_CASE_POLL, test_hot_reload_watcher_poll_fn}
};

void test_asset_hot_reload_watcher_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ASSET_HOT_RELOAD_SUITE_NAME;
    suite.cases = k_hot_reload_cases;
    suite.case_count = sizeof(k_hot_reload_cases) / sizeof(k_hot_reload_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
