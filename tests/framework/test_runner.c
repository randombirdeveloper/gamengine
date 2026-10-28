#include "framework/test_runner.h"
#include <stdbool.h>
#include <stdio.h>
#include "core/core_defs.h"
#include "core/string_view.h"

static bool string_view_contains_subview(StringView haystack, StringView needle)
{
    size_t offset = INDEX_FIRST;

    if (needle.length_bytes == SIZE_ZERO) {
        return true;
    }
    if (needle.length_bytes > haystack.length_bytes) {
        return false;
    }
    for (offset = INDEX_FIRST; offset <= (haystack.length_bytes - needle.length_bytes); offset += INDEX_STEP) {
        StringView window = {0};
        if (string_view_slice(haystack, offset, needle.length_bytes, &window) == ENGINE_RESULT_OK &&
            string_view_equals(window, needle)) {
            return true;
        }
    }
    return false;
}

static StringView parse_suite_filter(int argc, char **argv)
{
    int idx = TEST_FIRST_CLI_ARG_INDEX;
    StringView flag_view = string_view_from_cstr(TEST_CLI_FLAG_SUITE);

    if (argv == NULL) {
        return string_view_empty();
    }
    while ((idx + TEST_FIRST_CLI_ARG_INDEX) < argc) {
        StringView arg_view = string_view_from_cstr(argv[idx]);
        if (string_view_equals(arg_view, flag_view)) {
            return string_view_from_cstr(argv[idx + TEST_FIRST_CLI_ARG_INDEX]);
        }
        idx += TEST_CLI_PAIR_STEP;
    }
    return string_view_empty();
}

static bool execute_single_case(const TestSuiteDesc *suite, const TestCaseDesc *test_case, uint64_t *out_assertions)
{
    TestCaseContext ctx = {0};
    Allocator *os_alloc = NULL;
    TrackingAllocatorStats stats = {0};
    bool has_leak_or_corruption = false;

    ctx.suite_name = suite->suite_name;
    ctx.case_name = test_case->case_name;
    if (os_memory_backend_init(&ctx.os_backend, &os_alloc) != ENGINE_RESULT_OK) {
        return false;
    }
    if (tracking_allocator_init(&ctx.tracking_allocator, os_alloc, &ctx.allocator) != ENGINE_RESULT_OK) {
        return false;
    }

    test_case->case_fn(&ctx);
    *out_assertions = (uint64_t)ctx.assertion_count;

    tracking_allocator_get_stats(&ctx.tracking_allocator, &stats);
    has_leak_or_corruption =
        (stats.active_allocated_bytes != SIZE_ZERO) ||
        (stats.active_allocation_count != U64_ZERO) ||
        (stats.invalid_free_count != COUNT_ZERO) ||
        (stats.alignment_violation_count != COUNT_ZERO) ||
        (os_memory_backend_active_bytes(&ctx.os_backend) != SIZE_ZERO) ||
        (os_memory_backend_active_blocks(&ctx.os_backend) != U64_ZERO);

    if (has_leak_or_corruption) {
        (void)fprintf(
            stderr,
            TEST_FMT_CASE_LEAK,
            test_case->case_name,
            stats.active_allocated_bytes,
            (unsigned long long)stats.active_allocation_count,
            stats.invalid_free_count,
            stats.alignment_violation_count);
        return false;
    }
    if (ctx.failed_assertion_count != COUNT_ZERO || ctx.assertion_count == COUNT_ZERO) {
        (void)fprintf(stderr, TEST_FMT_CASE_FAIL, test_case->case_name, ctx.failed_assertion_count);
        return false;
    }

    (void)fprintf(stdout, TEST_FMT_CASE_PASS, test_case->case_name);
    return true;
}

void test_runner_init(TestRunner *runner)
{
    if (runner != NULL) {
        *runner = (TestRunner){0};
    }
}

EngineResult test_runner_register_suite(TestRunner *runner, const TestSuiteDesc *suite_desc)
{
    if (runner == NULL || suite_desc == NULL || suite_desc->suite_name == NULL ||
        suite_desc->cases == NULL || suite_desc->case_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (runner->suite_count >= TEST_MAX_SUITES || suite_desc->case_count > TEST_MAX_CASES_PER_SUITE) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    runner->suites[runner->suite_count] = *suite_desc;
    runner->suite_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

int test_runner_execute(TestRunner *runner, int argc, char **argv)
{
    StringView filter = parse_suite_filter(argc, argv);
    size_t s_idx = INDEX_FIRST;
    size_t c_idx = INDEX_FIRST;

    if (runner == NULL || runner->suite_count == SIZE_ZERO) {
        return EXIT_CODE_FAILURE;
    }

    for (s_idx = INDEX_FIRST; s_idx < runner->suite_count; s_idx += INDEX_STEP) {
        const TestSuiteDesc *suite = &runner->suites[s_idx];
        StringView suite_view = string_view_from_cstr(suite->suite_name);
        if (!string_view_is_empty(filter) && !string_view_contains_subview(suite_view, filter)) {
            continue;
        }
        runner->executed_suite_count += SIZE_ONE;
        (void)fprintf(stdout, TEST_FMT_SUITE_HEADER, suite->suite_name, suite->case_count);
        for (c_idx = INDEX_FIRST; c_idx < suite->case_count; c_idx += INDEX_STEP) {
            uint64_t case_assertions = U64_ZERO;
            bool passed = execute_single_case(suite, &suite->cases[c_idx], &case_assertions);
            runner->executed_case_count += SIZE_ONE;
            runner->total_assertion_count += case_assertions;
            if (passed) {
                runner->passed_case_count += SIZE_ONE;
            } else {
                runner->failed_case_count += SIZE_ONE;
            }
        }
    }

    if (runner->executed_suite_count == SIZE_ZERO) {
        (void)fprintf(stderr, TEST_FMT_NO_MATCH, filter.bytes);
        return EXIT_CODE_FAILURE;
    }

    (void)fprintf(
        stdout,
        TEST_FMT_SUMMARY,
        runner->executed_suite_count,
        runner->executed_case_count,
        runner->passed_case_count,
        runner->failed_case_count,
        (unsigned long long)runner->total_assertion_count);

    return (runner->failed_case_count == SIZE_ZERO) ? EXIT_CODE_SUCCESS : EXIT_CODE_FAILURE;
}
