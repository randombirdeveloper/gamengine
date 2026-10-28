#include "audio/test_audio_engine.h"
#include <string.h>
#include "audio/audio_backend.h"
#include "audio/audio_defs.h"
#include "audio/audio_engine.h"
#include "audio/audio_spatial3d.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/test_audio_engine_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult audio_eng_oom_op(Allocator *allocator, void *user_data)
{
    AudioEngine *eng = NULL;
    MockAudioBackend *mock = (MockAudioBackend *)user_data;
    AudioBackendVTable vtable = mock_audio_backend_vtable();
    AudioSpec spec = audio_spec_default();
    EngineResult status = audio_engine_create(allocator, &vtable, mock, &spec, &eng);
    if (status == ENGINE_RESULT_OK) {
        status = audio_engine_destroy(eng);
    }
    return status;
}

static void test_play_update_and_submit(TestCaseContext *ctx)
{
    MockAudioBackend *mock = NULL;
    AudioBackendVTable vtable = {0};
    AudioEngine *engine = NULL;
    AudioSpec spec = audio_spec_default();
    float pcm[TEST_AUDIO_ENG_SAMPLE_COUNT] = {0};
    Handle voice = {0};

    for (size_t i = INDEX_FIRST; i < TEST_AUDIO_ENG_SAMPLE_COUNT; i += INDEX_STEP) {
        pcm[i] = TEST_AUDIO_ENG_SAMPLE_VALUE;
    }

    TEST_CHECK_OK(ctx, mock_audio_backend_create(ctx->allocator, &mock));
    vtable = mock_audio_backend_vtable();

    TEST_CHECK_OK(ctx, audio_engine_create(ctx->allocator, &vtable, mock, &spec, &engine));
    TEST_CHECK_OK(
        ctx,
        audio_engine_play_2d(
            engine, pcm, TEST_AUDIO_ENG_SAMPLE_COUNT, AUDIO_BUS_SFX, AUDIO_VOLUME_MAX, AUDIO_PAN_CENTER, false, &voice));

    audio_engine_update(engine);
    TEST_CHECK_TRUE(ctx, mock_audio_backend_submitted_frame_count(mock) > SIZE_ZERO);

    TEST_CHECK_OK(ctx, audio_engine_destroy(engine));
    TEST_CHECK_OK(ctx, mock_audio_backend_destroy(mock));
}

static void test_spatial_emit_and_oom(TestCaseContext *ctx)
{
    MockAudioBackend *mock = NULL;
    AudioBackendVTable vtable = {0};
    AudioEngine *engine = NULL;
    AudioSpec spec = audio_spec_default();
    float pcm[TEST_AUDIO_ENG_SAMPLE_COUNT] = {0};
    AudioSpatialEmitter emitter = audio_spatial_emitter_default();
    Handle voice = {0};

    for (size_t i = INDEX_FIRST; i < TEST_AUDIO_ENG_SAMPLE_COUNT; i += INDEX_STEP) {
        pcm[i] = TEST_AUDIO_ENG_SAMPLE_VALUE;
    }
    emitter.pos_x = TEST_AUDIO_ENG_EMITTER_X;
    emitter.pos_z = TEST_AUDIO_ENG_EMITTER_Z;

    TEST_CHECK_OK(ctx, mock_audio_backend_create(ctx->allocator, &mock));
    vtable = mock_audio_backend_vtable();

    TEST_CHECK_OK(ctx, audio_engine_create(ctx->allocator, &vtable, mock, &spec, &engine));
    TEST_CHECK_OK(
        ctx,
        audio_engine_play_spatial(
            engine, pcm, TEST_AUDIO_ENG_SAMPLE_COUNT, AUDIO_BUS_SFX, &emitter, AUDIO_VOLUME_MAX, true, &voice));

    audio_engine_update(engine);
    TEST_CHECK_TRUE(ctx, mock_audio_backend_submitted_frame_count(mock) > SIZE_ZERO);

    audio_engine_stop(engine, voice);
    TEST_CHECK_OK(ctx, audio_engine_destroy(engine));

    fixture_memory_run_oom_sweep(ctx, audio_eng_oom_op, mock, FIXTURE_OOM_DEFAULT_MAX_CALLS);
    TEST_CHECK_OK(ctx, mock_audio_backend_destroy(mock));
}

static const TestCaseDesc k_audio_eng_cases[] = {
    {TEST_CASE_AUDIO_ENG_PLAY_UPDATE_SUBMIT, test_play_update_and_submit},
    {TEST_CASE_AUDIO_ENG_SPATIAL_AND_OOM, test_spatial_emit_and_oom}};

void test_audio_engine_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_AUDIO_ENG_SUITE_NAME;
    suite.cases = k_audio_eng_cases;
    suite.case_count = sizeof(k_audio_eng_cases) / sizeof(k_audio_eng_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
