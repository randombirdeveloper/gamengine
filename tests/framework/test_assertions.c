#include "framework/test_assertions.h"
#include <stdio.h>
#include "core/core_defs.h"
#include "framework/test_defs.h"

static void record_assertion(
    TestCaseContext *ctx,
    bool passed,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    if (ctx == NULL) {
        return;
    }
    ctx->assertion_count += U32_ONE;
    if (!passed) {
        ctx->failed_assertion_count += U32_ONE;
        (void)fprintf(stderr, TEST_FMT_ASSERT_FAIL, file_path, line_number, expression_text);
    }
}

void test_assert_true(
    TestCaseContext *ctx,
    bool condition,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, condition, file_path, line_number, expression_text);
}

void test_assert_false(
    TestCaseContext *ctx,
    bool condition,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, !condition, file_path, line_number, expression_text);
}

void test_assert_result_eq(
    TestCaseContext *ctx,
    EngineResult actual,
    EngineResult expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, actual == expected, file_path, line_number, expression_text);
}

void test_assert_i64_eq(
    TestCaseContext *ctx,
    int64_t actual,
    int64_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, actual == expected, file_path, line_number, expression_text);
}

void test_assert_u32_eq(
    TestCaseContext *ctx,
    uint32_t actual,
    uint32_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, actual == expected, file_path, line_number, expression_text);
}

void test_assert_u64_eq(
    TestCaseContext *ctx,
    uint64_t actual,
    uint64_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, actual == expected, file_path, line_number, expression_text);
}

void test_assert_size_eq(
    TestCaseContext *ctx,
    size_t actual,
    size_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, actual == expected, file_path, line_number, expression_text);
}

void test_assert_float_near(
    TestCaseContext *ctx,
    float actual,
    float expected,
    float epsilon,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    float diff = (actual >= expected) ? (actual - expected) : (expected - actual);
    record_assertion(ctx, diff <= epsilon, file_path, line_number, expression_text);
}

void test_assert_double_near(
    TestCaseContext *ctx,
    double actual,
    double expected,
    double epsilon,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    double diff = (actual >= expected) ? (actual - expected) : (expected - actual);
    record_assertion(ctx, diff <= epsilon, file_path, line_number, expression_text);
}

void test_assert_ptr_not_null(
    TestCaseContext *ctx,
    const void *ptr,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, ptr != NULL, file_path, line_number, expression_text);
}

void test_assert_ptr_null(
    TestCaseContext *ctx,
    const void *ptr,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, ptr == NULL, file_path, line_number, expression_text);
}

void test_assert_string_view_eq(
    TestCaseContext *ctx,
    StringView actual,
    StringView expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    record_assertion(ctx, string_view_equals(actual, expected), file_path, line_number, expression_text);
}

void test_assert_cstr_eq(
    TestCaseContext *ctx,
    const char *actual,
    const char *expected,
    const char *file_path,
    int line_number,
    const char *expression_text)
{
    bool eq = false;
    if (actual == NULL && expected == NULL) {
        eq = true;
    } else if (actual != NULL && expected != NULL) {
        eq = string_view_equals(string_view_from_cstr(actual), string_view_from_cstr(expected));
    }
    record_assertion(ctx, eq, file_path, line_number, expression_text);
}
