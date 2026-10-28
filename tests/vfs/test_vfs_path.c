#include "vfs/test_vfs_path.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_path_defs.h"
#include "vfs/vfs_path.h"

static void test_parse_and_normalize_nominal(TestCaseContext *ctx)
{
    VfsParsedUri parsed = {0};
    char joined[VFS_MAX_OS_PATH_BYTES] = {0};
    size_t joined_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_path_validate_scheme(string_view_from_cstr(TEST_VFS_SCHEME_ASSETS)));
    TEST_CHECK_OK(ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_VALID), &parsed));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, vfs_parsed_uri_scheme_view(&parsed), string_view_from_cstr(TEST_VFS_SCHEME_ASSETS));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, vfs_parsed_uri_relative_view(&parsed), string_view_from_cstr(TEST_VFS_NORM_HERO));

    TEST_CHECK_OK(
        ctx,
        vfs_path_join_os(
            string_view_from_cstr(TEST_VFS_ROOT_DIR),
            string_view_from_cstr(TEST_VFS_REL_FILE),
            joined,
            sizeof(joined),
            &joined_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx,
        string_view_from_parts(joined, joined_len),
        string_view_from_cstr(TEST_VFS_JOINED_EXPECTED));
}

static void test_security_traversal_and_bounds(TestCaseContext *ctx)
{
    VfsParsedUri parsed = {0};
    char tiny_buf[TEST_VFS_TINY_BUF_CAP] = {0};
    size_t out_len = SIZE_ZERO;
    StringView null_injected = string_view_from_parts(TEST_VFS_NULL_INJECT_RAW, TEST_VFS_NULL_INJECT_LEN);

    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_DOTDOT), &parsed),
        ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED);
    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_DRIVE), &parsed),
        ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED);
    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_LEADING_SLASH), &parsed),
        ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED);
    TEST_CHECK_RESULT(
        ctx,
        vfs_path_normalize_relative(null_injected, parsed.relative_path, sizeof(parsed.relative_path), &out_len),
        ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED);

    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_BAD_PREFIX), &parsed),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_UPPER_SCHEME), &parsed),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_from_cstr(TEST_VFS_URI_EMPTY_REL), &parsed),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, vfs_path_parse_uri(string_view_empty(), NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(
        ctx,
        vfs_path_normalize_relative(
            string_view_from_cstr(TEST_VFS_NORM_HERO), tiny_buf, sizeof(tiny_buf), &out_len),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(
        ctx,
        vfs_path_join_os(
            string_view_from_cstr(TEST_VFS_ROOT_DIR),
            string_view_from_cstr(TEST_VFS_REL_FILE),
            tiny_buf,
            sizeof(tiny_buf),
            &out_len),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static const TestCaseDesc k_vfs_path_cases[] = {
    {TEST_CASE_VFS_PATH_PARSE_AND_NORMALIZE, test_parse_and_normalize_nominal},
    {TEST_CASE_VFS_PATH_SECURITY_AND_BOUNDS, test_security_traversal_and_bounds}};

void test_vfs_path_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_PATH_SUITE_NAME;
    suite.cases = k_vfs_path_cases;
    suite.case_count = sizeof(k_vfs_path_cases) / sizeof(k_vfs_path_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
