#include "debug/test_frame_telemetry.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "debug/frame_telemetry.h"
#include "debug/frame_telemetry_defs.h"
#include "debug/test_frame_telemetry_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "vfs/vfs_backend_mock.h"

static EngineResult telemetry_oom(Allocator *allocator, void *user_data)
{
    (void)user_data;
    FrameTelemetry telemetry = {0};
    EngineResult status = frame_telemetry_init(&telemetry, allocator, TEST_FRAME_TELEMETRY_CAPACITY);
    if (status == ENGINE_RESULT_OK) {
        status = frame_telemetry_record(&telemetry, TEST_FRAME_TELEMETRY_INTERVAL, TEST_FRAME_TELEMETRY_WORK);
    }
    engine_result_ignore(frame_telemetry_cleanup(&telemetry));
    return status;
}

static void test_telemetry_export(TestCaseContext *context)
{
    FrameTelemetry telemetry = {0};
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(context, frame_telemetry_init(&telemetry, context->allocator, TEST_FRAME_TELEMETRY_CAPACITY));
    TEST_CHECK_OK(context, frame_telemetry_record(&telemetry, TEST_FRAME_TELEMETRY_INTERVAL, TEST_FRAME_TELEMETRY_WORK));
    TEST_CHECK_OK(context, frame_telemetry_record(&telemetry, TEST_FRAME_TELEMETRY_INTERVAL, TEST_FRAME_TELEMETRY_WORK));
    TEST_CHECK_RESULT(context, frame_telemetry_record(&telemetry, TEST_FRAME_TELEMETRY_INTERVAL, TEST_FRAME_TELEMETRY_WORK), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(context, frame_telemetry_record(&telemetry, NAN, TEST_FRAME_TELEMETRY_WORK), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, false, &mock));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FRAME_TELEMETRY_SCHEME), I32_ZERO, vfs_backend_mock_as_backend(mock), true));
    StringView uri = string_view_from_cstr(TEST_FRAME_TELEMETRY_URI);
    TEST_CHECK_OK(context, frame_telemetry_export(&telemetry, &vfs, uri));
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(context, vfs_context_read_entire_file(&vfs, uri, context->allocator, &bytes, &count));
    TEST_CHECK_TRUE(context, count > sizeof(FRAME_TELEMETRY_HEADER));
    TEST_CHECK_TRUE(context, memcmp(bytes, FRAME_TELEMETRY_HEADER, sizeof(FRAME_TELEMETRY_HEADER) - INDEX_STEP) == I32_ZERO);
    TEST_CHECK_OK(context, allocator_free(context->allocator, bytes, count));
    vfs_backend_mock_set_faults(mock, false, true, false);
    TEST_CHECK_TRUE(context, frame_telemetry_export(&telemetry, &vfs, uri) != ENGINE_RESULT_OK);
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    TEST_CHECK_OK(context, frame_telemetry_cleanup(&telemetry));
    TEST_CHECK_OK(context, frame_telemetry_cleanup(&telemetry));
}

static void test_telemetry_oom(TestCaseContext *context)
{
    FrameTelemetry telemetry = {0};
    TEST_CHECK_RESULT(context, frame_telemetry_init(NULL, context->allocator, TEST_FRAME_TELEMETRY_CAPACITY), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, frame_telemetry_init(&telemetry, NULL, TEST_FRAME_TELEMETRY_CAPACITY), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, frame_telemetry_init(&telemetry, context->allocator, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, frame_telemetry_record(&telemetry, DOUBLE_ZERO, DOUBLE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, frame_telemetry_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fixture_memory_run_oom_sweep(context, telemetry_oom, NULL, TEST_FRAME_TELEMETRY_OOM_LIMIT);
}

void test_frame_telemetry_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FRAME_TELEMETRY_CASE, test_telemetry_export},
        {TEST_FRAME_TELEMETRY_OOM, test_telemetry_oom}
    };
    TestSuiteDesc suite = {TEST_FRAME_TELEMETRY_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
