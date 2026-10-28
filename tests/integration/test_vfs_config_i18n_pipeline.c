#include "integration/test_vfs_config_i18n_pipeline.h"
#include "config/config_defs.h"
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"
#include "integration/test_vfs_config_i18n_pipeline_defs.h"
#include "vfs/vfs_backend_os.h"

static EngineResult triad_full_oom_op(Allocator *failing_alloc, void *user_data)
{
    FixtureDataTriad triad = {0};
    EngineResult st = fixture_data_triad_create_mock(failing_alloc, &triad);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = log_emit_by_code(
        triad.logger, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_PIPE_LOG_CODE), NULL, SIZE_ZERO);
    if (st == ENGINE_RESULT_OK) {
        st = log_context_flush(triad.logger);
    }
    fixture_data_triad_destroy(&triad);
    return st;
}

static void test_mock_triad_bootstrap_locale_reorder_and_logging(TestCaseContext *ctx)
{
    FixtureDataTriad triad = {0};
    StringId prompt_id = U32_ZERO;
    char *formatted = NULL;
    size_t fmt_len = SIZE_ZERO;
    uint32_t gen_initial = U32_ZERO;
    uint8_t *log_bytes = NULL;
    size_t log_size = SIZE_ZERO;
    I18nFormatParam tr_params[] = {
        {string_view_from_cstr(TEST_PIPE_PARAM_BINDING), string_view_from_cstr(TEST_PIPE_VAL_KEY_E)},
        {string_view_from_cstr(TEST_PIPE_PARAM_TARGET), string_view_from_cstr(TEST_PIPE_VAL_TARGET_TR)}};
    I18nFormatParam en_params[] = {
        {string_view_from_cstr(TEST_PIPE_PARAM_BINDING), string_view_from_cstr(TEST_PIPE_VAL_KEY_E)},
        {string_view_from_cstr(TEST_PIPE_PARAM_TARGET), string_view_from_cstr(TEST_PIPE_VAL_TARGET_EN)}};
    LogField log_field = log_field_string(
        string_view_from_cstr(TEST_PIPE_LOG_FIELD_LOCALE), string_view_from_cstr(TEST_PIPE_LOCALE_EN));

    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, i18n_active_locale_tag(triad.i18n), string_view_from_cstr(TEST_PIPE_LOCALE_TR));

    TEST_CHECK_OK(ctx, i18n_intern_key(triad.i18n, string_view_from_cstr(TEST_PIPE_KEY_INTERACT), &prompt_id));
    TEST_CHECK_OK(
        ctx, i18n_format_text(
                 triad.i18n, ctx->allocator, prompt_id,
                 tr_params, sizeof(tr_params) / sizeof(tr_params[INDEX_FIRST]), &formatted, &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, fmt_len), string_view_from_cstr(TEST_PIPE_EXP_PROMPT_TR));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, fmt_len));

    gen_initial = i18n_locale_generation(triad.i18n);
    TEST_CHECK_OK(ctx, i18n_set_active_locale(triad.i18n, string_view_from_cstr(TEST_PIPE_LOCALE_EN)));
    TEST_CHECK_TRUE(ctx, i18n_locale_generation(triad.i18n) > gen_initial);

    TEST_CHECK_OK(
        ctx, i18n_format_text(
                 triad.i18n, ctx->allocator, prompt_id,
                 en_params, sizeof(en_params) / sizeof(en_params[INDEX_FIRST]), &formatted, &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, fmt_len), string_view_from_cstr(TEST_PIPE_EXP_PROMPT_EN));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, fmt_len));

    TEST_CHECK_OK(
        ctx, log_emit_by_code(
                 triad.logger, LOG_SEVERITY_INFO,
                 string_view_from_cstr(TEST_PIPE_LOG_CODE), &log_field, SIZE_ONE));
    TEST_CHECK_OK(ctx, log_context_flush(triad.logger));
    TEST_CHECK_SIZE_EQ(ctx, log_sink_memory_count(triad.memory_log_sink), SIZE_ONE);

    TEST_CHECK_OK(
        ctx, vfs_context_read_entire_file(
                 &triad.vfs, string_view_from_cstr(TEST_PIPE_LOG_URI),
                 ctx->allocator, &log_bytes, &log_size));
    TEST_CHECK_TRUE(ctx, log_size > SIZE_ZERO);
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, log_bytes, log_size));

    fixture_data_triad_destroy(&triad);
}

static void mount_ro_os_dir(TestCaseContext *ctx, VfsContext *vfs, const char *scheme, const char *dir)
{
    VfsBackendOs *os_back = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_os_create(ctx->allocator, string_view_from_cstr(dir), true, &os_back));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 vfs, string_view_from_cstr(scheme), TEST_PIPE_PRIO, vfs_backend_os_as_backend(os_back), true));
}

static void test_real_disk_configs_locale_parity_and_triad_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    ConfigStore *all_cfg = NULL;
    I18nContext *i18n = NULL;
    const I18nCatalog *en_cat = NULL;
    const I18nCatalog *tr_cat = NULL;
    StringView result_msg = {0};
    const char *cfg_uris[] = {
        TEST_PIPE_URI_MOUNTS, TEST_PIPE_URI_MEMORY, TEST_PIPE_URI_ENGINE,
        TEST_PIPE_URI_RENDERER, TEST_PIPE_URI_PHYSICS, TEST_PIPE_URI_AUDIO};
    const ConfigFieldSchema disk_schema[] = {
        {TEST_PIPE_KEY_MOUNT_CFG, CONFIG_VALUE_TYPE_STRING, true, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND},
        {TEST_PIPE_KEY_PERM_MB, CONFIG_VALUE_TYPE_INT64, true, TEST_PIPE_MIN_POS, TEST_PIPE_MAX_BIG},
        {TEST_PIPE_KEY_WIN_W, CONFIG_VALUE_TYPE_INT64, true, TEST_PIPE_MIN_POS, TEST_PIPE_MAX_BIG},
        {TEST_PIPE_KEY_GRAV_2D, CONFIG_VALUE_TYPE_VEC3, true, TEST_PIPE_GRAV_MIN, TEST_PIPE_GRAV_MAX},
        {TEST_PIPE_KEY_AUDIO_RATE, CONFIG_VALUE_TYPE_INT64, true, TEST_PIPE_MIN_POS, TEST_PIPE_MAX_BIG}};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    mount_ro_os_dir(ctx, &vfs, TEST_PIPE_SCHEME_BOOT, TEST_PIPE_DIR_BOOT);
    mount_ro_os_dir(ctx, &vfs, TEST_PIPE_SCHEME_CFG, TEST_PIPE_DIR_CFG);
    mount_ro_os_dir(ctx, &vfs, TEST_PIPE_SCHEME_LOC, TEST_PIPE_DIR_LOC);

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &all_cfg));
    for (size_t idx = INDEX_FIRST; idx < (sizeof(cfg_uris) / sizeof(cfg_uris[INDEX_FIRST])); idx += INDEX_STEP) {
        TEST_CHECK_OK(ctx, config_parser_load_vfs(all_cfg, &vfs, string_view_from_cstr(cfg_uris[idx]), ctx->allocator));
    }
    TEST_CHECK_OK(
        ctx, config_schema_validate_section(
                 all_cfg, disk_schema, sizeof(disk_schema) / sizeof(disk_schema[INDEX_FIRST])));

    TEST_CHECK_OK(
        ctx, i18n_context_create_from_vfs(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_PIPE_URI_MANIFEST),
                 string_view_from_cstr(TEST_PIPE_LOCALE_TR), &i18n));

    en_cat = i18n_find_catalog(i18n, string_view_from_cstr(TEST_PIPE_LOCALE_EN));
    tr_cat = i18n_find_catalog(i18n, string_view_from_cstr(TEST_PIPE_LOCALE_TR));
    TEST_CHECK_NOT_NULL(ctx, en_cat);
    TEST_CHECK_NOT_NULL(ctx, tr_cat);
    TEST_CHECK_OK(ctx, i18n_catalog_verify_parity(en_cat, tr_cat));

    for (int code = (int)ENGINE_RESULT_OK; code < (int)ENGINE_RESULT_COUNT; code += (int)SIZE_ONE) {
        const char *loc_key = engine_result_to_locale_key((EngineResult)code);
        TEST_CHECK_OK(ctx, i18n_get_text_by_key(i18n, string_view_from_cstr(loc_key), &result_msg));
    }
    TEST_CHECK_U64_EQ(ctx, i18n_missing_translation_count(i18n), U64_ZERO);

    TEST_CHECK_OK(ctx, i18n_context_destroy(i18n));
    TEST_CHECK_OK(ctx, config_store_destroy(all_cfg));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));

    fixture_memory_run_oom_sweep(ctx, triad_full_oom_op, NULL, TEST_PIPE_OOM_MAX_CALLS);
}

static const TestCaseDesc k_pipeline_cases[] = {
    {TEST_CASE_PIPELINE_MOCK_TRIAD_REORDER_AND_LOG, test_mock_triad_bootstrap_locale_reorder_and_logging},
    {TEST_CASE_PIPELINE_REAL_DATA_PARITY_AND_OOM, test_real_disk_configs_locale_parity_and_triad_oom}};

void test_vfs_config_i18n_pipeline_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PIPELINE_SUITE_NAME;
    suite.cases = k_pipeline_cases;
    suite.case_count = sizeof(k_pipeline_cases) / sizeof(k_pipeline_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
