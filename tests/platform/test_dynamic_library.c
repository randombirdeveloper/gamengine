#include "platform/test_dynamic_library.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_mock/mock_dynamic_library.h"
#include "platform/dynamic_library.h"
#include "platform/test_dynamic_library_defs.h"

static void mock_symbol(void)
{
}

static void test_lifecycle_and_symbol_resolution(TestCaseContext *ctx)
{
    DynamicLibraryFunction symbol = NULL;
    MockDynamicLibraryBackend backend = {0};
    DynamicLibrary library = {0};
    DynamicLibraryVTable vtable = mock_dynamic_library_vtable();
    TEST_CHECK_OK(ctx, mock_dynamic_library_init(
        &backend, TEST_DYNAMIC_LIBRARY_PATH, TEST_DYNAMIC_LIBRARY_SYMBOL, mock_symbol));
    TEST_CHECK_OK(ctx, dynamic_library_open(
        &library, &vtable, &backend, TEST_DYNAMIC_LIBRARY_PATH));
    TEST_CHECK_TRUE(ctx, library.is_open);
    TEST_CHECK_OK(ctx, dynamic_library_load_symbol(
        &library, TEST_DYNAMIC_LIBRARY_SYMBOL, &symbol));
    TEST_CHECK_TRUE(ctx, symbol == mock_symbol);
    TEST_CHECK_RESULT(ctx, dynamic_library_open(
        &library, &vtable, &backend, TEST_DYNAMIC_LIBRARY_PATH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, dynamic_library_close(&library));
    TEST_CHECK_FALSE(ctx, library.is_open);
    TEST_CHECK_U32_EQ(ctx, backend.open_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, backend.close_count, U32_ONE);
}

static void test_invalid_arguments_and_backend_failures(TestCaseContext *ctx)
{
    DynamicLibraryFunction symbol = NULL;
    MockDynamicLibraryBackend backend = {0};
    DynamicLibrary library = {0};
    DynamicLibraryVTable vtable = mock_dynamic_library_vtable();
    TEST_CHECK_OK(ctx, mock_dynamic_library_init(
        &backend, TEST_DYNAMIC_LIBRARY_PATH, TEST_DYNAMIC_LIBRARY_SYMBOL, mock_symbol));
    TEST_CHECK_RESULT(ctx, dynamic_library_open(NULL, &vtable, &backend,
        TEST_DYNAMIC_LIBRARY_PATH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dynamic_library_open(&library, NULL, &backend,
        TEST_DYNAMIC_LIBRARY_PATH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dynamic_library_load_symbol(&library,
        TEST_DYNAMIC_LIBRARY_SYMBOL, &symbol), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dynamic_library_close(&library), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    mock_dynamic_library_set_results(
        &backend, ENGINE_RESULT_ERR_NOT_FOUND, ENGINE_RESULT_OK);
    TEST_CHECK_RESULT(ctx, dynamic_library_open(&library, &vtable, &backend,
        TEST_DYNAMIC_LIBRARY_PATH), ENGINE_RESULT_ERR_NOT_FOUND);
}

static const TestCaseDesc k_cases[] = {
    {TEST_DYNAMIC_LIBRARY_LIFECYCLE, test_lifecycle_and_symbol_resolution},
    {TEST_DYNAMIC_LIBRARY_BOUNDS, test_invalid_arguments_and_backend_failures}
};

void test_dynamic_library_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DYNAMIC_LIBRARY_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
