#ifndef TESTS_FRAMEWORK_TEST_ASSERTIONS_H
#define TESTS_FRAMEWORK_TEST_ASSERTIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "core/string_view.h"
#include "framework/test_runner.h"

void test_assert_true(
    TestCaseContext *ctx,
    bool condition,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_false(
    TestCaseContext *ctx,
    bool condition,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_result_eq(
    TestCaseContext *ctx,
    EngineResult actual,
    EngineResult expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_i64_eq(
    TestCaseContext *ctx,
    int64_t actual,
    int64_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_u32_eq(
    TestCaseContext *ctx,
    uint32_t actual,
    uint32_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_u64_eq(
    TestCaseContext *ctx,
    uint64_t actual,
    uint64_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_size_eq(
    TestCaseContext *ctx,
    size_t actual,
    size_t expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_float_near(
    TestCaseContext *ctx,
    float actual,
    float expected,
    float epsilon,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_double_near(
    TestCaseContext *ctx,
    double actual,
    double expected,
    double epsilon,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_ptr_not_null(
    TestCaseContext *ctx,
    const void *ptr,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_ptr_null(
    TestCaseContext *ctx,
    const void *ptr,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_string_view_eq(
    TestCaseContext *ctx,
    StringView actual,
    StringView expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

void test_assert_cstr_eq(
    TestCaseContext *ctx,
    const char *actual,
    const char *expected,
    const char *file_path,
    int line_number,
    const char *expression_text);

#define TEST_CHECK_TRUE(ctx, cond) \
    test_assert_true((ctx), (cond), __FILE__, __LINE__, #cond)

#define TEST_CHECK_FALSE(ctx, cond) \
    test_assert_false((ctx), (cond), __FILE__, __LINE__, #cond)

#define TEST_CHECK_RESULT(ctx, actual, expected) \
    test_assert_result_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_OK(ctx, actual) \
    test_assert_result_eq((ctx), (actual), ENGINE_RESULT_OK, __FILE__, __LINE__, #actual)

#define TEST_CHECK_I64_EQ(ctx, actual, expected) \
    test_assert_i64_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_U32_EQ(ctx, actual, expected) \
    test_assert_u32_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_U64_EQ(ctx, actual, expected) \
    test_assert_u64_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_SIZE_EQ(ctx, actual, expected) \
    test_assert_size_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_FLOAT_NEAR(ctx, actual, expected, eps) \
    test_assert_float_near((ctx), (actual), (expected), (eps), __FILE__, __LINE__, #actual)

#define TEST_CHECK_DOUBLE_NEAR(ctx, actual, expected, eps) \
    test_assert_double_near((ctx), (actual), (expected), (eps), __FILE__, __LINE__, #actual)

#define TEST_CHECK_NOT_NULL(ctx, ptr) \
    test_assert_ptr_not_null((ctx), (ptr), __FILE__, __LINE__, #ptr)

#define TEST_CHECK_NULL(ctx, ptr) \
    test_assert_ptr_null((ctx), (ptr), __FILE__, __LINE__, #ptr)

#define TEST_CHECK_STR_VIEW_EQ(ctx, actual, expected) \
    test_assert_string_view_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#define TEST_CHECK_CSTR_EQ(ctx, actual, expected) \
    test_assert_cstr_eq((ctx), (actual), (expected), __FILE__, __LINE__, #actual)

#endif
