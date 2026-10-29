#include "integration/test_vertical_slice_data_validation.h"
#include <string.h>
#include "assets/asset_manifest.h"
#include "config/config_parser.h"
#include "config/config_store.h"
#include "framework/test_assertions.h"
#include "integration/test_vertical_slice_data_validation_defs.h"
#include "scene/scene_defs.h"
#include "vfs/vfs_backend_os.h"

static EngineResult read_file_os(
    Allocator *allocator,
    const char *path,
    uint8_t **out_bytes,
    size_t *out_size)
{
    VfsBackendOs *os_back = NULL;
    EngineResult res = vfs_backend_os_create(allocator, string_view_from_cstr("."), false, &os_back);
    if (res != ENGINE_RESULT_OK) return res;

    VfsBackend backend = vfs_backend_os_as_backend(os_back);
    res = vfs_backend_read_all(&backend, string_view_from_cstr(path), allocator, out_bytes, out_size);
    engine_result_ignore(vfs_backend_os_destroy(os_back));
    return res;
}

static void test_vertical_slice_locale_parity_fn(TestCaseContext *ctx)
{
    uint8_t *en_bytes = NULL;
    size_t en_size = (size_t)TEST_DATA_VAL_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_EN_LOC, &en_bytes, &en_size));
    TEST_CHECK_NOT_NULL(ctx, en_bytes);

    uint8_t *tr_bytes = NULL;
    size_t tr_size = (size_t)TEST_DATA_VAL_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_TR_LOC, &tr_bytes, &tr_size));
    TEST_CHECK_NOT_NULL(ctx, tr_bytes);

    ConfigStore *store_en = NULL;
    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store_en));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store_en, string_view_from_parts((const char *)en_bytes, en_size)));

    ConfigStore *store_tr = NULL;
    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store_tr));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store_tr, string_view_from_parts((const char *)tr_bytes, tr_size)));

    size_t en_count = config_store_entry_count(store_en);
    size_t tr_count = config_store_entry_count(store_tr);
    TEST_CHECK_TRUE(ctx, en_count > (size_t)TEST_DATA_VAL_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)en_count, (uint32_t)tr_count);

    for (size_t i = (size_t)TEST_DATA_VAL_U32_ZERO; i < en_count; ++i) {
        StringView key = {0};
        const ConfigValue *val_en = NULL;
        TEST_CHECK_OK(ctx, config_store_entry_at(store_en, i, &key, &val_en));
        const ConfigValue *val_tr = NULL;
        TEST_CHECK_OK(ctx, config_store_find(store_tr, key, &val_tr));
        TEST_CHECK_NOT_NULL(ctx, val_tr);
    }

    for (size_t i = (size_t)TEST_DATA_VAL_U32_ZERO; i < tr_count; ++i) {
        StringView key = {0};
        const ConfigValue *val_tr = NULL;
        TEST_CHECK_OK(ctx, config_store_entry_at(store_tr, i, &key, &val_tr));
        const ConfigValue *val_en = NULL;
        TEST_CHECK_OK(ctx, config_store_find(store_en, key, &val_en));
        TEST_CHECK_NOT_NULL(ctx, val_en);
    }

    engine_result_ignore(config_store_destroy(store_en));
    engine_result_ignore(config_store_destroy(store_tr));
    engine_result_ignore(allocator_free(ctx->allocator, en_bytes, en_size));
    engine_result_ignore(allocator_free(ctx->allocator, tr_bytes, tr_size));
}

static void test_vertical_slice_manifest_resolution_fn(TestCaseContext *ctx)
{
    uint8_t *bytes = NULL;
    size_t size = (size_t)TEST_DATA_VAL_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_MANIFEST, &bytes, &size));
    TEST_CHECK_NOT_NULL(ctx, bytes);

    AssetManifest manifest = {0};
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, TEST_DATA_VAL_INITIAL_CAP, &manifest));
    TEST_CHECK_OK(ctx, asset_manifest_parse_text(ctx->allocator, string_view_from_parts((const char *)bytes, size), &manifest));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)manifest.count, TEST_DATA_VAL_EXPECTED_ASSETS);

    const char *names[TEST_DATA_VAL_EXPECTED_ASSETS] = {
        TEST_ASSET_HERO_ATLAS,
        TEST_ASSET_ARENA_TILEMAP,
        TEST_ASSET_HERO_ANIM,
        TEST_ASSET_BGM,
        TEST_ASSET_COIN_SFX,
        TEST_ASSET_UI_FONT
    };

    StringView prefix = string_view_from_cstr(TEST_URI_PREFIX_ASSETS);
    for (uint32_t i = TEST_DATA_VAL_U32_ZERO; i < TEST_DATA_VAL_EXPECTED_ASSETS; ++i) {
        const AssetManifestRecord *rec = NULL;
        TEST_CHECK_OK(ctx, asset_manifest_find_by_name(&manifest, string_view_from_cstr(names[i]), &rec));
        TEST_CHECK_NOT_NULL(ctx, rec);
        TEST_CHECK_TRUE(ctx, string_view_starts_with(string_view_from_parts(rec->uri, rec->uri_length), prefix));
    }

    engine_result_ignore(asset_manifest_destroy(&manifest));
    engine_result_ignore(allocator_free(ctx->allocator, bytes, size));
}

static void test_vertical_slice_configs_validity_fn(TestCaseContext *ctx)
{
    const char *configs[TEST_DATA_VAL_CONFIG_COUNT] = {
        TEST_PATH_CFG_AUDIO,
        TEST_PATH_CFG_ENGINE,
        TEST_PATH_CFG_INPUT,
        TEST_PATH_CFG_MEMORY,
        TEST_PATH_CFG_PHYSICS,
        TEST_PATH_CFG_RENDERER,
        TEST_PATH_CFG_USER
    };

    for (uint32_t i = TEST_DATA_VAL_U32_ZERO; i < TEST_DATA_VAL_CONFIG_COUNT; ++i) {
        uint8_t *bytes = NULL;
        size_t size = (size_t)TEST_DATA_VAL_U32_ZERO;
        TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, configs[i], &bytes, &size));
        TEST_CHECK_NOT_NULL(ctx, bytes);

        ConfigStore *store = NULL;
        TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
        TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_parts((const char *)bytes, size)));
        TEST_CHECK_TRUE(ctx, config_store_entry_count(store) > (size_t)TEST_DATA_VAL_U32_ZERO);

        engine_result_ignore(config_store_destroy(store));
        engine_result_ignore(allocator_free(ctx->allocator, bytes, size));
    }
}

static void test_vertical_slice_scene_validity_fn(TestCaseContext *ctx)
{
    uint8_t *bytes = NULL;
    size_t size = (size_t)TEST_DATA_VAL_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_SCENE, &bytes, &size));
    TEST_CHECK_NOT_NULL(ctx, bytes);
    TEST_CHECK_TRUE(ctx, size >= sizeof(SceneHeader));

    const SceneHeader *hdr = (const SceneHeader *)bytes;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)memcmp(hdr->magic, SCENE_MAGIC, SCENE_MAGIC_LEN), TEST_DATA_VAL_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, hdr->version, SCENE_FORMAT_VERSION);

    engine_result_ignore(allocator_free(ctx->allocator, bytes, size));
}

void test_vertical_slice_data_validation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc CASES[] = {
        { TEST_CASE_LOCALE_PARITY, test_vertical_slice_locale_parity_fn },
        { TEST_CASE_MANIFEST_RESOLUTION, test_vertical_slice_manifest_resolution_fn },
        { TEST_CASE_CONFIG_VALIDITY, test_vertical_slice_configs_validity_fn },
        { TEST_CASE_SCENE_VALIDITY, test_vertical_slice_scene_validity_fn }
    };

    static const TestSuiteDesc SUITE = {
        .suite_name = TEST_SUITE_DATA_VALIDATION,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[TEST_DATA_VAL_U32_ZERO])
    };

    engine_result_ignore(test_runner_register_suite(runner, &SUITE));
}
