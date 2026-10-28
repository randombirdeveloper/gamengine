#include "fixtures/fixture_vfs_config.h"
#include "config/config_defs.h"
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "fixtures/fixture_vfs_config_defs.h"

static ByteSpan cstr_as_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult populate_and_mount_mocks(Allocator *alloc, FixtureDataTriad *triad)
{
    EngineResult st = vfs_context_create(alloc, &triad->vfs);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    triad->has_vfs = true;
    st = vfs_backend_mock_create(alloc, true, &triad->config_mock);
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            triad->config_mock, string_view_from_cstr(FIXTURE_VFS_FILE_ENGINE_CFG),
            cstr_as_span(FIXTURE_MOCK_ENGINE_CFG_TEXT), FIXTURE_MOCK_TICKS);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            triad->config_mock, string_view_from_cstr(FIXTURE_VFS_FILE_INPUT_CFG),
            cstr_as_span(FIXTURE_MOCK_INPUT_CFG_TEXT), FIXTURE_MOCK_TICKS);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_context_mount(
            &triad->vfs, string_view_from_cstr(FIXTURE_VFS_SCHEME_CONFIG),
            FIXTURE_MOCK_PRIO, vfs_backend_mock_as_backend(triad->config_mock), true);
        if (st == ENGINE_RESULT_OK) {
            triad->config_mock = NULL;
        }
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_create(alloc, true, &triad->locales_mock);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            triad->locales_mock, string_view_from_cstr(FIXTURE_VFS_FILE_MANIFEST),
            cstr_as_span(FIXTURE_MOCK_MANIFEST_TEXT), FIXTURE_MOCK_TICKS);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            triad->locales_mock, string_view_from_cstr(FIXTURE_VFS_FILE_EN_LOC),
            cstr_as_span(FIXTURE_MOCK_EN_LOC_TEXT), FIXTURE_MOCK_TICKS);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            triad->locales_mock, string_view_from_cstr(FIXTURE_VFS_FILE_TR_LOC),
            cstr_as_span(FIXTURE_MOCK_TR_LOC_TEXT), FIXTURE_MOCK_TICKS);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_context_mount(
            &triad->vfs, string_view_from_cstr(FIXTURE_VFS_SCHEME_LOCALES),
            FIXTURE_MOCK_PRIO, vfs_backend_mock_as_backend(triad->locales_mock), true);
        if (st == ENGINE_RESULT_OK) {
            triad->locales_mock = NULL;
        }
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_create(alloc, false, &triad->user_mock);
    }
    if (st == ENGINE_RESULT_OK) {
        st = vfs_context_mount(
            &triad->vfs, string_view_from_cstr(FIXTURE_VFS_SCHEME_USER),
            FIXTURE_MOCK_PRIO, vfs_backend_mock_as_backend(triad->user_mock), true);
        if (st == ENGINE_RESULT_OK) {
            triad->user_mock = NULL;
        }
    }
    return st;
}

EngineResult fixture_data_triad_create_mock(Allocator *allocator, FixtureDataTriad *out_triad)
{
    const ConfigFieldSchema engine_schema[] = {
        {FIXTURE_CFG_KEY_HZ, CONFIG_VALUE_TYPE_FLOAT64, true, FIXTURE_CFG_HZ_MIN, FIXTURE_CFG_HZ_MAX},
        {FIXTURE_CFG_KEY_STARTUP_LOC, CONFIG_VALUE_TYPE_STRING, true, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND},
        {FIXTURE_CFG_KEY_MANIFEST_URI, CONFIG_VALUE_TYPE_STRING, true, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND},
        {FIXTURE_CFG_KEY_LOG_SEV, CONFIG_VALUE_TYPE_STRING, true, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND},
        {FIXTURE_CFG_KEY_LOG_URI, CONFIG_VALUE_TYPE_STRING, true, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND},
        {FIXTURE_CFG_KEY_LOG_CAP, CONFIG_VALUE_TYPE_INT64, true, FIXTURE_CFG_LOG_CAP_MIN, FIXTURE_CFG_LOG_CAP_MAX}};
    StringView startup_loc = {0};
    StringView manifest_uri = {0};
    StringView sev_str = {0};
    StringView log_uri = {0};
    int64_t ring_cap = (int64_t)SIZE_ZERO;
    LogSeverity min_sev = LOG_SEVERITY_INFO;
    EngineResult st = ENGINE_RESULT_OK;

    if (allocator == NULL || out_triad == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_triad = (FixtureDataTriad)CORE_ZERO_INIT;
    out_triad->allocator = allocator;

    st = populate_and_mount_mocks(allocator, out_triad);
    if (st == ENGINE_RESULT_OK) {
        st = config_store_create(allocator, &out_triad->engine_config);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_parser_load_vfs(
            out_triad->engine_config, &out_triad->vfs,
            string_view_from_cstr(FIXTURE_VFS_URI_ENGINE_CFG), allocator);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_schema_validate_section(
            out_triad->engine_config, engine_schema, sizeof(engine_schema) / sizeof(engine_schema[INDEX_FIRST]));
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_get_string(out_triad->engine_config, string_view_from_cstr(FIXTURE_CFG_KEY_STARTUP_LOC), &startup_loc);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_get_string(out_triad->engine_config, string_view_from_cstr(FIXTURE_CFG_KEY_MANIFEST_URI), &manifest_uri);
    }
    if (st == ENGINE_RESULT_OK) {
        st = i18n_context_create_from_vfs(allocator, &out_triad->vfs, manifest_uri, startup_loc, &out_triad->i18n);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_get_string(out_triad->engine_config, string_view_from_cstr(FIXTURE_CFG_KEY_LOG_SEV), &sev_str);
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_severity_parse(sev_str, &min_sev);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_get_string(out_triad->engine_config, string_view_from_cstr(FIXTURE_CFG_KEY_LOG_URI), &log_uri);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_get_int64(out_triad->engine_config, string_view_from_cstr(FIXTURE_CFG_KEY_LOG_CAP), &ring_cap);
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_context_create(allocator, min_sev, &out_triad->logger);
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_sink_memory_create(allocator, (size_t)ring_cap, &out_triad->memory_log_sink);
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_context_add_sink(out_triad->logger, log_sink_memory_as_sink(out_triad->memory_log_sink, false));
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_sink_vfs_create(allocator, &out_triad->vfs, log_uri, false, &out_triad->vfs_log_sink);
    }
    if (st == ENGINE_RESULT_OK) {
        st = log_context_add_sink(out_triad->logger, log_sink_vfs_as_sink(out_triad->vfs_log_sink, false));
    }
    if (st != ENGINE_RESULT_OK) {
        fixture_data_triad_destroy(out_triad);
    }
    return st;
}

void fixture_data_triad_destroy(FixtureDataTriad *triad)
{
    if (triad == NULL) {
        return;
    }
    if (triad->logger != NULL) {
        engine_result_ignore(log_context_destroy(triad->logger));
    }
    if (triad->vfs_log_sink != NULL) {
        engine_result_ignore(log_sink_vfs_destroy(triad->vfs_log_sink));
    }
    if (triad->memory_log_sink != NULL) {
        engine_result_ignore(log_sink_memory_destroy(triad->memory_log_sink));
    }
    if (triad->i18n != NULL) {
        engine_result_ignore(i18n_context_destroy(triad->i18n));
    }
    if (triad->engine_config != NULL) {
        engine_result_ignore(config_store_destroy(triad->engine_config));
    }
    if (triad->config_mock != NULL) {
        engine_result_ignore(vfs_backend_mock_destroy(triad->config_mock));
    }
    if (triad->locales_mock != NULL) {
        engine_result_ignore(vfs_backend_mock_destroy(triad->locales_mock));
    }
    if (triad->user_mock != NULL) {
        engine_result_ignore(vfs_backend_mock_destroy(triad->user_mock));
    }
    if (triad->has_vfs) {
        engine_result_ignore(vfs_context_destroy(&triad->vfs));
    }
    *triad = (FixtureDataTriad)CORE_ZERO_INIT;
}
