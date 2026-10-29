#include "assets/test_asset_registry.h"
#include <string.h>
#include "assets/asset_registry.h"
#include "assets/loader_raw_binary.h"
#include "assets/test_asset_registry_defs.h"
#include "core/hash_fnv1a.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static void test_registry_lifecycle_acquire_release_and_hot_reload(TestCaseContext *ctx)
{
    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("assets"), 0, vfs_backend_mock_as_backend(mock), true));

    uint8_t raw_init[TEST_REGISTRY_RAW_LEN] = {
        TEST_REGISTRY_RAW_ORIGINAL_BYTE, TEST_REGISTRY_RAW_ORIGINAL_BYTE,
        TEST_REGISTRY_RAW_ORIGINAL_BYTE, TEST_REGISTRY_RAW_ORIGINAL_BYTE
    };
    ByteSpan span_init = { raw_init, TEST_REGISTRY_RAW_LEN };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("hero.bin"), span_init, 1U));

    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, 4U, &manifest));
    AssetManifestRecord rec_hero = {
        .asset_id = hash_fnv1a64_string_view(string_view_from_cstr(TEST_REGISTRY_NAME_HERO)),
        .asset_type = ASSET_TYPE_RAW_BINARY,
        .logical_name_length = strlen(TEST_REGISTRY_NAME_HERO),
        .uri_length = strlen(TEST_REGISTRY_URI_HERO)
    };
    asset_string_copy(rec_hero.logical_name, sizeof(rec_hero.logical_name), TEST_REGISTRY_NAME_HERO, rec_hero.logical_name_length);
    asset_string_copy(rec_hero.uri, sizeof(rec_hero.uri), TEST_REGISTRY_URI_HERO, rec_hero.uri_length);
    TEST_CHECK_OK(ctx, asset_manifest_add_record(&manifest, &rec_hero));

    AssetRegistry registry;
    TEST_CHECK_OK(ctx, asset_registry_create(ctx->allocator, &vfs, &manifest, 4U, &registry));

    AssetLoaderVTable raw_vtable;
    TEST_CHECK_OK(ctx, loader_raw_binary_create_vtable(&raw_vtable));
    TEST_CHECK_OK(ctx, asset_registry_register_loader(&registry, &raw_vtable));

    AssetHandle handle1 = ASSET_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, asset_registry_acquire_by_name(&registry, string_view_from_cstr(TEST_REGISTRY_NAME_HERO), &handle1));
    TEST_CHECK_TRUE(ctx, asset_handle_is_valid(handle1));

    void *data1 = NULL;
    TEST_CHECK_OK(ctx, asset_registry_get_data(&registry, handle1, &data1));
    TEST_CHECK_NOT_NULL(ctx, data1);
    AssetRawBinary *raw_bin = (AssetRawBinary *)data1;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)raw_bin->byte_count, TEST_REGISTRY_RAW_LEN);
    TEST_CHECK_U32_EQ(ctx, raw_bin->bytes[0], TEST_REGISTRY_RAW_ORIGINAL_BYTE);

    AssetHandle handle2 = ASSET_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, asset_registry_acquire_by_name(&registry, string_view_from_cstr(TEST_REGISTRY_NAME_HERO), &handle2));
    TEST_CHECK_TRUE(ctx, asset_handle_equal(handle1, handle2));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)asset_registry_active_count(&registry), 1U);

    uint8_t raw_reload[TEST_REGISTRY_RAW_LEN] = {
        TEST_REGISTRY_RAW_RELOADED_BYTE, TEST_REGISTRY_RAW_RELOADED_BYTE,
        TEST_REGISTRY_RAW_RELOADED_BYTE, TEST_REGISTRY_RAW_RELOADED_BYTE
    };
    ByteSpan span_reload = { raw_reload, TEST_REGISTRY_RAW_LEN };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("hero.bin"), span_reload, 2U));
    TEST_CHECK_OK(ctx, asset_registry_reload(&registry, handle1));

    void *data_reloaded = NULL;
    TEST_CHECK_OK(ctx, asset_registry_get_data(&registry, handle1, &data_reloaded));
    TEST_CHECK_NOT_NULL(ctx, data_reloaded);
    AssetRawBinary *raw_bin_reloaded = (AssetRawBinary *)data_reloaded;
    TEST_CHECK_U32_EQ(ctx, raw_bin_reloaded->bytes[0], TEST_REGISTRY_RAW_RELOADED_BYTE);

    TEST_CHECK_OK(ctx, asset_registry_release(&registry, handle1));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)asset_registry_active_count(&registry), 1U);

    TEST_CHECK_OK(ctx, asset_registry_release(&registry, handle2));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)asset_registry_active_count(&registry), 0U);

    AssetLoadState state = ASSET_STATE_READY;
    TEST_CHECK_OK(ctx, asset_registry_get_state(&registry, handle1, &state));
    TEST_CHECK_U32_EQ(ctx, state, ASSET_STATE_UNLOADED);

    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_registry_invalid_args_and_stale_handles(TestCaseContext *ctx)
{
    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, 4U, &manifest));

    AssetRegistry registry;
    TEST_CHECK_RESULT(ctx, asset_registry_create(NULL, &vfs, &manifest, 4U, &registry), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, asset_registry_create(ctx->allocator, &vfs, &manifest, 4U, &registry));

    AssetHandle bad_handle = { 999U, 1U };
    TEST_CHECK_RESULT(ctx, asset_registry_release(&registry, bad_handle), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    void *dummy_data = NULL;
    TEST_CHECK_RESULT(ctx, asset_registry_get_data(&registry, bad_handle, &dummy_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    AssetHandle nonexistent_handle = ASSET_HANDLE_INVALID;
    TEST_CHECK_RESULT(ctx, asset_registry_acquire_by_name(
        &registry, string_view_from_cstr("missing"), &nonexistent_handle), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc REGISTRY_TEST_CASES[] = {
    { TEST_REGISTRY_CASE_LIFECYCLE, test_registry_lifecycle_acquire_release_and_hot_reload },
    { TEST_REGISTRY_CASE_GUARDS, test_registry_invalid_args_and_stale_handles }
};

void test_asset_registry_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_REGISTRY_SUITE_NAME;
    suite.cases = REGISTRY_TEST_CASES;
    suite.case_count = sizeof(REGISTRY_TEST_CASES) / sizeof(REGISTRY_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
