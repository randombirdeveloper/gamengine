#ifndef TESTS_FRAMEWORK_TEST_RUNNER_H
#define TESTS_FRAMEWORK_TEST_RUNNER_H

#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "framework/test_defs.h"
#include "memory/allocator.h"
#include "memory/os_memory_backend.h"
#include "memory/tracking_allocator.h"

typedef struct TestCaseContext {
    OsMemoryBackend os_backend;
    TrackingAllocator tracking_allocator;
    Allocator *allocator;
    const char *suite_name;
    const char *case_name;
    uint32_t assertion_count;
    uint32_t failed_assertion_count;
} TestCaseContext;

typedef void (*TestCaseFn)(TestCaseContext *ctx);

typedef struct TestCaseDesc {
    const char *case_name;
    TestCaseFn case_fn;
} TestCaseDesc;

typedef struct TestSuiteDesc {
    const char *suite_name;
    const TestCaseDesc *cases;
    size_t case_count;
} TestSuiteDesc;

typedef struct TestRunner {
    TestSuiteDesc suites[TEST_MAX_SUITES];
    size_t suite_count;
    size_t executed_suite_count;
    size_t executed_case_count;
    size_t passed_case_count;
    size_t failed_case_count;
    uint64_t total_assertion_count;
} TestRunner;

void test_runner_init(TestRunner *runner);

EngineResult test_runner_register_suite(
    TestRunner *runner,
    const TestSuiteDesc *suite_desc);

int test_runner_execute(TestRunner *runner, int argc, char **argv);

#endif
