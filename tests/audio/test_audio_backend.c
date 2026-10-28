#include "audio/test_audio_backend.h"
#include <string.h>
#include "audio/audio_backend.h"
#include "audio/audio_defs.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/test_audio_backend_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_audio_backend_spec_default(TestCaseContext *ctx)
{
    AudioSpec spec = audio_spec_default();
    TEST_CHECK_U32_EQ(ctx, spec.sample_rate, AUDIO_SAMPLE_RATE_DEFAULT);
    TEST_CHECK_U32_EQ(ctx, spec.channels, AUDIO_CHANNELS_DEFAULT);
    TEST_CHECK_U32_EQ(ctx, spec.buffer_frames, AUDIO_BUFFER_FRAMES_DEFAULT);
}

static void test_audio_backend_invalid_arguments(TestCaseContext *ctx)
{
    AudioBackend backend = {0};
    AudioBackendVTable vtable = mock_audio_backend_vtable();
    AudioSpec spec = audio_spec_default();

    TEST_CHECK_TRUE(
        ctx,
        audio_backend_init(NULL, &vtable, NULL, &spec) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_init(&backend, NULL, NULL, &spec) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_submit_frames(NULL, NULL, SIZE_ZERO) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_pause(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_resume(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_shutdown(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_audio_backend_cases[] = {
    {TEST_CASE_AUDIO_BACKEND_SPEC, test_audio_backend_spec_default},
    {TEST_CASE_AUDIO_BACKEND_BOUNDS, test_audio_backend_invalid_arguments}};

void test_audio_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_AUDIO_BACKEND_SUITE_NAME;
    suite.cases = k_audio_backend_cases;
    suite.case_count = sizeof(k_audio_backend_cases) / sizeof(k_audio_backend_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
