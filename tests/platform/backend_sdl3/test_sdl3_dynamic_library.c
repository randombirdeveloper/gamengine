#include "platform/backend_sdl3/test_sdl3_dynamic_library.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_sdl3/sdl3_dynamic_library.h"
#include "platform/backend_sdl3/test_sdl3_dynamic_library_defs.h"

static void test_vtable_contract(TestCaseContext *ctx)
{
    DynamicLibraryVTable vtable = sdl3_dynamic_library_vtable();
    TEST_CHECK_TRUE(ctx, vtable.open != NULL);
    TEST_CHECK_TRUE(ctx, vtable.load_symbol != NULL);
    TEST_CHECK_TRUE(ctx, vtable.close != NULL);
    TEST_CHECK_RESULT(ctx, vtable.open(NULL, NULL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, vtable.load_symbol(NULL, NULL, NULL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, vtable.close(NULL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_cases[] = {
    {TEST_SDL3_DYNAMIC_LIBRARY_CASE, test_vtable_contract}
};

void test_sdl3_dynamic_library_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL3_DYNAMIC_LIBRARY_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
