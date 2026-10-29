#include "integration/test_corrupt_data_resilience.h"
#include <string.h>
#include "assets/loader_audio_wav.h"
#include "assets/loader_sprite_atlas.h"
#include "config/config_parser.h"
#include "config/config_store.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_utf8.h"
#include "integration/test_corrupt_data_resilience_defs.h"
#include "scene/property_reflection.h"
#include "scene/scene_serializer.h"
#include "vfs/vfs_archive_format.h"

static void test_corrupt_config_resilience_fn(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;
    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));

    EngineResult res = config_parser_parse_text(store, string_view_from_cstr(TEST_CORRUPT_CFG_UNCLOSED));
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = config_parser_parse_text(store, string_view_from_cstr(TEST_CORRUPT_CFG_UNTERMINATED));
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = config_parser_parse_text(store, string_view_from_cstr(TEST_CORRUPT_CFG_BAD_TOKEN));
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    engine_result_ignore(config_store_destroy(store));
}

static void test_corrupt_vfs_archive_resilience_fn(TestCaseContext *ctx)
{
    uint8_t garbage[TEST_CORRUPT_GARBAGE_SIZE];
    memset(garbage, (int)TEST_CORRUPT_GARBAGE_BYTE, sizeof(garbage));

    VfsArchiveHeaderDisk hdr;
    size_t dir_bytes = (size_t)TEST_CORRUPT_U32_ZERO;

    ByteSpan bad_span = { garbage, sizeof(garbage) };
    EngineResult res = vfs_archive_validate_header(bad_span, &hdr, &dir_bytes);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    ByteSpan tiny_span = { garbage, sizeof(uint32_t) };
    res = vfs_archive_validate_header(tiny_span, &hdr, &dir_bytes);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);
}

static void test_corrupt_utf8_resilience_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, i18n_utf8_validate(string_view_from_cstr(TEST_CORRUPT_UTF8_OVERLONG)), ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(ctx, i18n_utf8_validate(string_view_from_cstr(TEST_CORRUPT_UTF8_TRUNCATED)), ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(ctx, i18n_utf8_validate(string_view_from_cstr(TEST_CORRUPT_UTF8_STRAY_CONT)), ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(ctx, i18n_utf8_validate(string_view_from_cstr(TEST_CORRUPT_UTF8_INVALID_LEAD)), ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
}

static void test_corrupt_scene_resilience_fn(TestCaseContext *ctx)
{
    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_CORRUPT_GARBAGE_SIZE));

    PropertyReflectionRegistry refl;
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl, ctx->allocator));

    uint8_t garbage[TEST_CORRUPT_GARBAGE_SIZE];
    memset(garbage, (int)TEST_CORRUPT_GARBAGE_BYTE, sizeof(garbage));

    EngineResult res = scene_serializer_load_from_buffer(&world, &refl, garbage, sizeof(garbage), ctx->allocator);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_serializer_load_from_buffer(&world, &refl, garbage, sizeof(uint32_t), ctx->allocator);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    engine_result_ignore(property_reflection_registry_shutdown(&refl));
    ecs_world_cleanup(&world);
}

static void test_corrupt_assets_resilience_fn(TestCaseContext *ctx)
{
    void *asset_data = NULL;
    StringView wav_sv = string_view_from_cstr(TEST_CORRUPT_WAV_HEADER);
    EngineResult res = loader_audio_wav_load(ctx->allocator, (const uint8_t *)wav_sv.bytes, wav_sv.length_bytes, &asset_data);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);
    TEST_CHECK_NULL(ctx, asset_data);

    StringView atlas_sv = string_view_from_cstr(TEST_CORRUPT_ATLAS_TEXT);
    res = loader_sprite_atlas_load(ctx->allocator, (const uint8_t *)atlas_sv.bytes, atlas_sv.length_bytes, &asset_data);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);
    TEST_CHECK_NULL(ctx, asset_data);
}

void test_corrupt_data_resilience_register_suite(TestRunner *runner)
{
    static const TestCaseDesc CASES[] = {
        { TEST_CASE_CORRUPT_CONFIG, test_corrupt_config_resilience_fn },
        { TEST_CASE_CORRUPT_VFS, test_corrupt_vfs_archive_resilience_fn },
        { TEST_CASE_CORRUPT_UTF8, test_corrupt_utf8_resilience_fn },
        { TEST_CASE_CORRUPT_SCENE, test_corrupt_scene_resilience_fn },
        { TEST_CASE_CORRUPT_ASSETS, test_corrupt_assets_resilience_fn }
    };

    static const TestSuiteDesc SUITE = {
        .suite_name = TEST_SUITE_CORRUPT_RESILIENCE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[TEST_CORRUPT_U32_ZERO])
    };

    engine_result_ignore(test_runner_register_suite(runner, &SUITE));
}
