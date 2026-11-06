#include "core/test_engine_run_options.h"
#include "core/core_defs.h"
#include "core/engine_run_options.h"
#include "core/engine_run_options_defs.h"
#include "core/test_engine_run_options_defs.h"
#include "framework/test_assertions.h"

static void test_options(TestCaseContext *context)
{
    EngineRunOptions options = {0};
    char *arguments[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_WIDTH, TEST_RUN_OPTIONS_WIDTH,
        ENGINE_RUN_FLAG_FRAMES, TEST_RUN_OPTIONS_FRAMES, ENGINE_RUN_FLAG_TELEMETRY, TEST_RUN_OPTIONS_URI,
        ENGINE_RUN_FLAG_BENCHMARK};
    TEST_CHECK_OK(context, engine_run_options_parse(TEST_RUN_OPTIONS_GOOD_ARGC, arguments, &options));
    TEST_CHECK_U32_EQ(context, options.width, TEST_RUN_OPTIONS_EXPECTED_WIDTH);
    TEST_CHECK_U32_EQ(context, options.frame_limit, TEST_RUN_OPTIONS_EXPECTED_FRAMES);
    TEST_CHECK_TRUE(context, options.benchmark);
    TEST_CHECK_TRUE(context, string_view_equals(options.telemetry_uri, string_view_from_cstr(TEST_RUN_OPTIONS_URI)));
    arguments[INDEX_SECOND + INDEX_STEP] = TEST_RUN_OPTIONS_BAD;
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_BAD_ARGC, arguments, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    arguments[INDEX_SECOND + INDEX_STEP] = TEST_RUN_OPTIONS_ZERO;
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_BAD_ARGC, arguments, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_MISSING_ARGC, arguments, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_GOOD_ARGC, NULL, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, engine_run_options_parse(I32_ZERO, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, engine_run_options_parse(I32_ZERO, NULL, &options));
    TEST_CHECK_U32_EQ(context, options.frame_limit, U32_ZERO);
}

static void test_snapshots(TestCaseContext *context)
{
    EngineRunOptions options = {0};
    char *arguments[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_SNAPSHOT, TEST_RUN_OPTIONS_SNAPSHOT_URI,
        ENGINE_RUN_FLAG_VARIANT, TEST_RUN_OPTIONS_VARIANT, ENGINE_RUN_FLAG_LOCALE, TEST_RUN_OPTIONS_LOCALE};
    TEST_CHECK_OK(context, engine_run_options_parse(TEST_RUN_OPTIONS_SNAPSHOT_ARGC, arguments, &options));
    TEST_CHECK_U32_EQ(context, options.snapshot_variant, TEST_RUN_OPTIONS_EXPECTED_VARIANT);
    TEST_CHECK_TRUE(context, string_view_equals(options.locale_tag, string_view_from_cstr(TEST_RUN_OPTIONS_LOCALE)));
    TEST_CHECK_TRUE(context, string_view_equals(options.snapshot_uri, string_view_from_cstr(TEST_RUN_OPTIONS_SNAPSHOT_URI)));
    arguments[INDEX_SECOND + INDEX_STEP] = TEST_RUN_OPTIONS_TRAVERSAL_URI;
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_SNAPSHOT_ARGC, arguments, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    char *missing_snapshot[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_VARIANT, TEST_RUN_OPTIONS_VARIANT};
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_ONLY_VARIANT_ARGC, missing_snapshot, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    char *route_args[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_ROUTE, TEST_RUN_OPTIONS_ROUTE_FULL_LEVEL};
    TEST_CHECK_OK(context, engine_run_options_parse(TEST_RUN_OPTIONS_ROUTE_ARGC, route_args, &options));
    TEST_CHECK_TRUE(context, string_view_equals(options.route_name, string_view_from_cstr(TEST_RUN_OPTIONS_ROUTE_FULL_LEVEL)));
    char *bad_route_args[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_ROUTE, TEST_RUN_OPTIONS_ROUTE_INVALID};
    TEST_CHECK_RESULT(context, engine_run_options_parse(TEST_RUN_OPTIONS_ROUTE_ARGC, bad_route_args, &options), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    char *project_args[] = {TEST_RUN_OPTIONS_PROGRAM, ENGINE_RUN_FLAG_PROJECT, TEST_RUN_OPTIONS_PROJECT_ROOT};
    TEST_CHECK_OK(context, engine_run_options_parse(TEST_RUN_OPTIONS_PROJECT_ARGC, project_args, &options));
    TEST_CHECK_TRUE(context, string_view_equals(options.project_root, string_view_from_cstr(TEST_RUN_OPTIONS_PROJECT_ROOT)));
}

void test_engine_run_options_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_RUN_OPTIONS_CASE, test_options}, {TEST_RUN_OPTIONS_SNAPSHOT_CASE, test_snapshots}};
    TestSuiteDesc suite = {TEST_RUN_OPTIONS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
