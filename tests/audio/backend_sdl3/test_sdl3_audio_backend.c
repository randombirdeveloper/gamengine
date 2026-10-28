#include "audio/backend_sdl3/test_sdl3_audio_backend.h"
#include <string.h>
#include "audio/audio_backend.h"
#include "audio/backend_sdl3/sdl3_audio_backend.h"
#include "audio/backend_sdl3/test_sdl3_audio_backend_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_sdl3_audio_create_destroy(TestCaseContext *ctx)
{
    Sdl3AudioBackend *backend = NULL;
    AudioBackendVTable vtable = {0};

    TEST_CHECK_OK(ctx, sdl3_audio_backend_create(ctx->allocator, &backend));
    TEST_CHECK_TRUE(ctx, backend != NULL);

    vtable = sdl3_audio_backend_vtable();
    TEST_CHECK_TRUE(ctx, vtable.init != NULL);
    TEST_CHECK_TRUE(ctx, vtable.submit_pcm_float32 != NULL);
    TEST_CHECK_TRUE(ctx, vtable.pause != NULL);
    TEST_CHECK_TRUE(ctx, vtable.resume != NULL);
    TEST_CHECK_TRUE(ctx, vtable.shutdown != NULL);

    TEST_CHECK_OK(ctx, sdl3_audio_backend_destroy(backend));
}

static void test_sdl3_audio_invalid_arguments(TestCaseContext *ctx)
{
    Sdl3AudioBackend *backend = NULL;
    AudioBackendVTable vtable = sdl3_audio_backend_vtable();

    TEST_CHECK_TRUE(
        ctx,
        sdl3_audio_backend_create(NULL, &backend) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_audio_backend_create(ctx->allocator, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_audio_backend_destroy(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_TRUE(
        ctx,
        vtable.init(NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        vtable.submit_pcm_float32(NULL, NULL, SIZE_ZERO) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        vtable.pause(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        vtable.resume(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        vtable.shutdown(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_sdl3_audio_cases[] = {
    {TEST_CASE_SDL3_AUDIO_LIFECYCLE, test_sdl3_audio_create_destroy},
    {TEST_CASE_SDL3_AUDIO_BOUNDS, test_sdl3_audio_invalid_arguments}};

void test_sdl3_audio_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL3_AUDIO_SUITE_NAME;
    suite.cases = k_sdl3_audio_cases;
    suite.case_count = sizeof(k_sdl3_audio_cases) / sizeof(k_sdl3_audio_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
