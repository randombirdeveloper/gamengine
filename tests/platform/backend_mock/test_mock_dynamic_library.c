#include "platform/backend_mock/test_mock_dynamic_library.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_mock/mock_dynamic_library.h"
#include "platform/backend_mock/test_mock_dynamic_library_defs.h"

static void mock_symbol(void)
{
}

static void test_configuration_and_failures(TestCaseContext *ctx)
{
    MockDynamicLibraryBackend backend = {0};
    TEST_CHECK_RESULT(ctx, mock_dynamic_library_init(NULL,
        TEST_MOCK_DYNAMIC_LIBRARY_PATH, TEST_MOCK_DYNAMIC_LIBRARY_SYMBOL,
        mock_symbol), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mock_dynamic_library_init(&backend,
        NULL, TEST_MOCK_DYNAMIC_LIBRARY_SYMBOL, mock_symbol),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, mock_dynamic_library_init(&backend,
        TEST_MOCK_DYNAMIC_LIBRARY_PATH, TEST_MOCK_DYNAMIC_LIBRARY_SYMBOL,
        mock_symbol));
    mock_dynamic_library_set_results(&backend,
        ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE, ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, backend.open_result,
        ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE);
    TEST_CHECK_RESULT(ctx, backend.symbol_result, ENGINE_RESULT_ERR_NOT_FOUND);
}

static const TestCaseDesc k_cases[] = {
    {TEST_MOCK_DYNAMIC_LIBRARY_CASE, test_configuration_and_failures}
};

void test_mock_dynamic_library_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_DYNAMIC_LIBRARY_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
