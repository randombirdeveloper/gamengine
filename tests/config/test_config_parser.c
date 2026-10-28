#include "config/test_config_parser.h"
#include "config/config_defs.h"
#include "config/config_parser.h"
#include "config/test_config_parser_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_defs.h"
#include "vfs/vfs_backend_mock.h"

static EngineResult parser_oom_op(Allocator *failing_alloc, void *user_data)
{
    ConfigStore *store = NULL;
    EngineResult st = config_store_create(failing_alloc, &store);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_PARSE_DOC));
    engine_result_ignore(config_store_destroy(store));
    return st;
}

static void test_parse_sections_tuples_arrays_vfs_and_cli(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    ConfigStore *store = NULL;
    StringView doc = string_view_from_cstr(TEST_CFG_PARSE_DOC);
    int64_t width_val = (int64_t)SIZE_ZERO;
    bool resizable_val = false;
    double rgba[CONFIG_VEC4_ARITY] = {0};
    const ConfigValue *modes = NULL;
    size_t mode_count = SIZE_ZERO;
    StringView cli_args[] = {
        string_view_from_cstr(TEST_CFG_CLI_ARG_FLAG),
        string_view_from_cstr(TEST_CFG_CLI_ARG_WIDTH),
        string_view_from_cstr(TEST_CFG_CLI_ARG_RESIZ)};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_CFG_VFS_FILE),
                 byte_span_from_parts((const uint8_t *)doc.bytes, doc.length_bytes), TEST_CFG_VFS_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_CFG_VFS_SCHEME),
                 TEST_CFG_VFS_PRIO, vfs_backend_mock_as_backend(mock), true));

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_OK(ctx, config_parser_load_vfs(store, &vfs, string_view_from_cstr(TEST_CFG_VFS_URI), ctx->allocator));

    TEST_CHECK_OK(ctx, config_store_get_int64(store, string_view_from_cstr(TEST_CFG_PARSE_KEY_WIDTH), &width_val));
    TEST_CHECK_I64_EQ(ctx, width_val, TEST_CFG_PARSE_EXP_WIDTH_INIT);
    TEST_CHECK_OK(ctx, config_store_get_tuple(store, string_view_from_cstr(TEST_CFG_PARSE_KEY_CLEAR), CONFIG_VEC4_ARITY, rgba));
    TEST_CHECK_DOUBLE_NEAR(ctx, rgba[CONFIG_VEC4_ARITY - SIZE_ONE], TEST_CFG_PARSE_EXP_ALPHA, TEST_DOUBLE_EPSILON);
    TEST_CHECK_OK(ctx, config_store_get_array(store, string_view_from_cstr(TEST_CFG_PARSE_KEY_MODES), &modes, &mode_count));
    TEST_CHECK_SIZE_EQ(ctx, mode_count, TEST_CFG_PARSE_EXP_MODES_CNT);
    TEST_CHECK_STR_VIEW_EQ(ctx, modes[INDEX_FIRST].string_val, string_view_from_cstr(TEST_CFG_PARSE_EXP_MODE_0));

    TEST_CHECK_OK(
        ctx, config_parser_apply_cli_overrides(
                 store, sizeof(cli_args) / sizeof(cli_args[INDEX_FIRST]), cli_args));
    TEST_CHECK_OK(ctx, config_store_get_int64(store, string_view_from_cstr(TEST_CFG_PARSE_KEY_WIDTH), &width_val));
    TEST_CHECK_I64_EQ(ctx, width_val, TEST_CFG_PARSE_EXP_WIDTH_CLI);
    TEST_CHECK_OK(ctx, config_store_get_bool(store, string_view_from_cstr(TEST_CFG_PARSE_KEY_RESIZABLE), &resizable_val));
    TEST_CHECK_FALSE(ctx, resizable_val);

    TEST_CHECK_OK(ctx, config_store_destroy(store));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_malformed_syntax_trailing_and_oom(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_RESULT(
        ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_BAD_ORPHAN_ASSIGN)),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    TEST_CHECK_RESULT(
        ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_BAD_MIXED_ARRAY)),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    TEST_CHECK_RESULT(
        ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_BAD_TRAILING_ARRAY)),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    TEST_CHECK_RESULT(
        ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_BAD_SINGLE_TUPLE)),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    TEST_CHECK_OK(ctx, config_store_destroy(store));

    fixture_memory_run_oom_sweep(ctx, parser_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_cfg_parser_cases[] = {
    {TEST_CASE_CFG_PARSE_FULL_GRAMMAR_AND_CLI, test_parse_sections_tuples_arrays_vfs_and_cli},
    {TEST_CASE_CFG_PARSE_SYNTAX_ERRORS_AND_OOM, test_malformed_syntax_trailing_and_oom}};

void test_config_parser_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_PARSE_SUITE_NAME;
    suite.cases = k_cfg_parser_cases;
    suite.case_count = sizeof(k_cfg_parser_cases) / sizeof(k_cfg_parser_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
