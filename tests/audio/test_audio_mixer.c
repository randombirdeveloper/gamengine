#include "audio/test_audio_mixer.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "audio/audio_mixer.h"
#include "audio/test_audio_mixer_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult audio_mixer_oom_op(Allocator *allocator, void *user_data)
{
    AudioMixer *mixer = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = audio_mixer_create(allocator, &mixer);
    if (status == ENGINE_RESULT_OK) {
        status = audio_mixer_destroy(mixer);
    }
    return status;
}

static void test_voices_buses_and_clamping(TestCaseContext *ctx)
{
    AudioMixer *mixer = NULL;
    Handle voice1 = {0};
    Handle voice2 = {0};
    float samples[TEST_AUDIO_MIXER_FRAMES] = {0};
    float render_out[TEST_AUDIO_MIXER_FRAMES * AUDIO_CHANNELS_DEFAULT] = {0};

    for (size_t i = INDEX_FIRST; i < TEST_AUDIO_MIXER_FRAMES; i += INDEX_STEP) {
        samples[i] = TEST_AUDIO_SAMPLE_PULSE;
    }

    TEST_CHECK_OK(ctx, audio_mixer_create(ctx->allocator, &mixer));
    TEST_CHECK_SIZE_EQ(ctx, audio_mixer_active_voice_count(mixer), SIZE_ZERO);

    TEST_CHECK_OK(
        ctx,
        audio_mixer_play(
            mixer, samples, TEST_AUDIO_MIXER_FRAMES, AUDIO_BUS_SFX, AUDIO_VOLUME_MAX, AUDIO_PAN_CENTER, false, &voice1));
    TEST_CHECK_SIZE_EQ(ctx, audio_mixer_active_voice_count(mixer), SIZE_ONE);

    audio_mixer_render_frames(mixer, render_out, TEST_AUDIO_MIXER_FRAMES / 2);
    TEST_CHECK_TRUE(ctx, render_out[INDEX_FIRST] > 0.0f);
    TEST_CHECK_TRUE(ctx, render_out[SIZE_ONE] > 0.0f);

    TEST_CHECK_OK(
        ctx,
        audio_mixer_play(
            mixer, samples, TEST_AUDIO_MIXER_FRAMES, AUDIO_BUS_MUSIC, AUDIO_VOLUME_MAX, AUDIO_PAN_LEFT, true, &voice2));
    TEST_CHECK_SIZE_EQ(ctx, audio_mixer_active_voice_count(mixer), (size_t)2U);

    audio_mixer_stop(mixer, voice1);
    TEST_CHECK_SIZE_EQ(ctx, audio_mixer_active_voice_count(mixer), SIZE_ONE);

    audio_mixer_stop(mixer, voice2);
    TEST_CHECK_SIZE_EQ(ctx, audio_mixer_active_voice_count(mixer), SIZE_ZERO);

    TEST_CHECK_OK(ctx, audio_mixer_destroy(mixer));
}

static void test_mute_loop_and_oom(TestCaseContext *ctx)
{
    AudioMixer *mixer = NULL;
    Handle voice = {0};
    float samples[TEST_AUDIO_MIXER_FRAMES] = {0};
    float render_out[TEST_AUDIO_MIXER_FRAMES * AUDIO_CHANNELS_DEFAULT] = {0};

    for (size_t i = INDEX_FIRST; i < TEST_AUDIO_MIXER_FRAMES; i += INDEX_STEP) {
        samples[i] = TEST_AUDIO_SAMPLE_PULSE;
    }

    TEST_CHECK_OK(ctx, audio_mixer_create(ctx->allocator, &mixer));
    TEST_CHECK_OK(
        ctx,
        audio_mixer_play(
            mixer, samples, TEST_AUDIO_MIXER_FRAMES, AUDIO_BUS_SFX, AUDIO_VOLUME_MAX, AUDIO_PAN_CENTER, true, &voice));

    audio_mixer_set_bus_mute(mixer, AUDIO_BUS_SFX, true);
    audio_mixer_render_frames(mixer, render_out, TEST_AUDIO_MIXER_FRAMES);
    TEST_CHECK_TRUE(ctx, render_out[INDEX_FIRST] == 0.0f);
    TEST_CHECK_TRUE(ctx, render_out[SIZE_ONE] == 0.0f);

    audio_mixer_set_bus_mute(mixer, AUDIO_BUS_SFX, false);
    audio_mixer_render_frames(mixer, render_out, TEST_AUDIO_MIXER_FRAMES);
    TEST_CHECK_TRUE(ctx, render_out[INDEX_FIRST] > 0.0f);

    TEST_CHECK_OK(ctx, audio_mixer_destroy(mixer));
    fixture_memory_run_oom_sweep(ctx, audio_mixer_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_audio_mixer_cases[] = {
    {TEST_CASE_AUDIO_MIXER_PLAY_AND_RENDER, test_voices_buses_and_clamping},
    {TEST_CASE_AUDIO_MIXER_MUTE_AND_OOM, test_mute_loop_and_oom}};

void test_audio_mixer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_AUDIO_MIXER_SUITE_NAME;
    suite.cases = k_audio_mixer_cases;
    suite.case_count = sizeof(k_audio_mixer_cases) / sizeof(k_audio_mixer_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
