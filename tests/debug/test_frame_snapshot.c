#include "debug/test_frame_snapshot.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "debug/frame_snapshot.h"
#include "debug/frame_snapshot_defs.h"
#include "debug/test_frame_snapshot_defs.h"
#include "memory/failing_allocator.h"
#include "vfs/vfs_backend_mock.h"
#include "core/core_defs.h"

static void test_bmp(TestCaseContext *context)
{
    VfsContext vfs = {0};
    VfsBackendMock *backend = NULL;
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, false, &backend));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FRAME_SNAPSHOT_SCHEME), I32_ZERO,
        vfs_backend_mock_as_backend(backend), true));
    const uint32_t pixels[TEST_FRAME_SNAPSHOT_PIXEL_COUNT] = TEST_FRAME_SNAPSHOT_PIXELS;
    StringView uri = string_view_from_cstr(TEST_FRAME_SNAPSHOT_URI);
    TEST_CHECK_OK(context, frame_snapshot_save_bgra(context->allocator, &vfs, uri,
        TEST_FRAME_SNAPSHOT_WIDTH, TEST_FRAME_SNAPSHOT_WIDTH, pixels, sizeof(pixels)));
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    TEST_CHECK_OK(context, vfs_context_read_entire_file(&vfs, uri, context->allocator, &bytes, &size));
    TEST_CHECK_SIZE_EQ(context, size, FRAME_SNAPSHOT_HEADER_BYTES + sizeof(pixels));
    TEST_CHECK_U32_EQ(context, bytes[INDEX_FIRST], FRAME_SNAPSHOT_SIGNATURE_B);
    TEST_CHECK_U32_EQ(context, bytes[INDEX_STEP], FRAME_SNAPSHOT_SIGNATURE_M);
    TEST_CHECK_TRUE(context, memcmp(bytes + FRAME_SNAPSHOT_HEADER_BYTES, pixels, sizeof(pixels)) == I32_ZERO);
    TEST_CHECK_OK(context, allocator_free(context->allocator, bytes, size));
    TEST_CHECK_RESULT(context, frame_snapshot_save_bgra(NULL, &vfs, uri,
        TEST_FRAME_SNAPSHOT_WIDTH, TEST_FRAME_SNAPSHOT_WIDTH, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, frame_snapshot_save_bgra(context->allocator, &vfs, uri,
        TEST_FRAME_SNAPSHOT_WIDTH, TEST_FRAME_SNAPSHOT_WIDTH, pixels, SIZE_ONE), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(context, frame_snapshot_save_bgra(context->allocator, &vfs, uri,
        UINT32_MAX, TEST_FRAME_SNAPSHOT_WIDTH, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FailingAllocator failing = {0};
    Allocator *allocator = NULL;
    TEST_CHECK_OK(context, failing_allocator_init(&failing, context->allocator, U64_ONE, false, &allocator));
    TEST_CHECK_RESULT(context, frame_snapshot_save_bgra(allocator, &vfs, uri,
        TEST_FRAME_SNAPSHOT_WIDTH, TEST_FRAME_SNAPSHOT_WIDTH, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
}

void test_frame_snapshot_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FRAME_SNAPSHOT_CASE, test_bmp}};
    TestSuiteDesc suite = {TEST_FRAME_SNAPSHOT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
