#include "audio/backend_mock/test_mock_audio_backend.h"
#include <string.h>
#include "audio/audio_backend.h"
#include "audio/audio_defs.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/backend_mock/test_mock_audio_backend_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult mock_audio_oom_op(Allocator *allocator, void *user_data)
{
    MockAudioBackend *mock = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = mock_audio_backend_create(allocator, &mock);
    if (status == ENGINE_RESULT_OK) {
        status = mock_audio_backend_destroy(mock);
    }
    return status;
}

static void test_submit_frames_and_playback_control(TestCaseContext *ctx)
{
    MockAudioBackend *mock = NULL;
    AudioBackendVTable vtable = {0};
    AudioBackend backend = {0};
    AudioSpec spec = audio_spec_default();
    float pcm_buffer[TEST_MOCK_AUDIO_FRAMES * AUDIO_CHANNELS_DEFAULT] = {0};

    for (size_t idx = INDEX_FIRST; idx < sizeof(pcm_buffer) / sizeof(pcm_buffer[INDEX_FIRST]); idx += INDEX_STEP) {
        pcm_buffer[idx] = TEST_MOCK_AUDIO_SAMPLE_VAL;
    }

    TEST_CHECK_OK(ctx, mock_audio_backend_create(ctx->allocator, &mock));
    vtable = mock_audio_backend_vtable();

    TEST_CHECK_OK(ctx, audio_backend_init(&backend, &vtable, mock, &spec));
    TEST_CHECK_TRUE(ctx, backend.is_active);

    TEST_CHECK_OK(ctx, audio_backend_submit_frames(&backend, pcm_buffer, TEST_MOCK_AUDIO_FRAMES));
    TEST_CHECK_SIZE_EQ(ctx, mock_audio_backend_submitted_frame_count(mock), TEST_MOCK_AUDIO_FRAMES);
    TEST_CHECK_TRUE(ctx, mock_audio_backend_get_sample(mock, INDEX_FIRST) == TEST_MOCK_AUDIO_SAMPLE_VAL);

    TEST_CHECK_OK(ctx, audio_backend_pause(&backend));
    TEST_CHECK_TRUE(ctx, mock_audio_backend_is_paused(mock));

    TEST_CHECK_OK(ctx, audio_backend_resume(&backend));
    TEST_CHECK_FALSE(ctx, mock_audio_backend_is_paused(mock));

    TEST_CHECK_OK(ctx, audio_backend_shutdown(&backend));
    TEST_CHECK_FALSE(ctx, backend.is_active);
    TEST_CHECK_OK(ctx, mock_audio_backend_destroy(mock));
}

static void test_oom_and_boundary_checks(TestCaseContext *ctx)
{
    AudioBackend backend = {0};
    AudioBackendVTable vtable = mock_audio_backend_vtable();
    AudioSpec spec = audio_spec_default();

    TEST_CHECK_TRUE(
        ctx,
        audio_backend_init(NULL, &vtable, NULL, &spec) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        audio_backend_submit_frames(&backend, NULL, TEST_MOCK_AUDIO_FRAMES) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    fixture_memory_run_oom_sweep(ctx, mock_audio_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_mock_audio_cases[] = {
    {TEST_CASE_MOCK_AUDIO_LIFECYCLE, test_submit_frames_and_playback_control},
    {TEST_CASE_MOCK_AUDIO_OOM, test_oom_and_boundary_checks}};

void test_mock_audio_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_AUDIO_SUITE_NAME;
    suite.cases = k_mock_audio_cases;
    suite.case_count = sizeof(k_mock_audio_cases) / sizeof(k_mock_audio_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
