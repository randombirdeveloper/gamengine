#include "game/test_fps_audio_playback.h"
#include "fixtures/fixture_fps_game.h"
#include <math.h>
#include "audio/backend_mock/mock_audio_backend.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_types.h"
#include "game/fps_audio_playback.h"
#include "game/test_fps_audio_playback_defs.h"

static void test_game_shot(TestCaseContext *context)
{
    MockAudioBackend *backend = NULL;
    AudioEngine *engine = NULL;
    FpsGameModule *module = NULL;
    AudioSpec spec = audio_spec_default();
    AudioBackendVTable vtable = mock_audio_backend_vtable();
    TEST_CHECK_OK(context, mock_audio_backend_create(context->allocator, &backend));
    TEST_CHECK_OK(context, audio_engine_create(context->allocator, &vtable, backend, &spec, &engine));
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(module));
    TEST_CHECK_OK(context, fps_game_module_set_audio(module, engine, NULL));
    AudioMonoClip clip = {0};
    clip.sample_count = TEST_FPS_PLAYBACK_SAMPLE_COUNT;
    clip.sample_rate_hz = spec.sample_rate;
    TEST_CHECK_OK(context, allocator_alloc(context->allocator, clip.sample_count * sizeof(float), _Alignof(float), (void **)&clip.samples));
    for (size_t index = INDEX_FIRST; index < clip.sample_count; index += INDEX_STEP) {
        clip.samples[index] = TEST_FPS_PLAYBACK_SAMPLE;
    }
    module->audio_clips[FPS_AUDIO_EVENT_RIFLE_SHOT] = clip;
    module->audio_gains[FPS_AUDIO_EVENT_RIFLE_SHOT] = AUDIO_VOLUME_MAX;
    TEST_CHECK_OK(context, fps_game_update(module->game, &(FpsGameInput){.move_forward = FLOAT_ZERO, .move_strafe = FLOAT_ZERO, .look_yaw_degrees = FLOAT_ZERO, .look_pitch_degrees = FLOAT_ZERO, .sprint = false, .jump = false, .fire = true, .reload = false, .switch_slot = FPS_WEAPON_AK47}, TEST_FPS_PLAYBACK_SECONDS));
    TEST_CHECK_OK(context, desc.vtable.update(module, TEST_FPS_PLAYBACK_SECONDS));
    TEST_CHECK_U64_EQ(context, audio_mixer_active_voice_count(audio_engine_mixer(engine)), U64_ONE);
    audio_engine_update(engine);
    TEST_CHECK_TRUE(context, fabsf(mock_audio_backend_get_sample(backend, INDEX_FIRST)) > FLOAT_ZERO);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    TEST_CHECK_U64_EQ(context, audio_mixer_active_voice_count(audio_engine_mixer(engine)), U64_ZERO);
    TEST_CHECK_OK(context, audio_engine_destroy(engine));
    TEST_CHECK_OK(context, mock_audio_backend_destroy(backend));
}

static void test_guards(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, fps_audio_playback_load(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_module_play_audio(NULL, FPS_AUDIO_EVENT_NONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fps_audio_playback_queue(NULL, FPS_AUDIO_EVENT_NONE);
    fps_audio_playback_shutdown(NULL);
    FpsGameModule *module = NULL;
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    TEST_CHECK_OK(context, fps_audio_playback_load(module));
    TEST_CHECK_OK(context, fps_game_module_play_audio(module, FPS_AUDIO_EVENT_RIFLE_SHOT));
    TEST_CHECK_RESULT(context, fps_game_module_play_audio(module, FPS_AUDIO_EVENT_COUNT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fps_audio_playback_queue(module, FPS_AUDIO_EVENT_COUNT);
    fps_audio_playback_queue(module, FPS_AUDIO_EVENT_NONE);
    TEST_CHECK_U32_EQ(context, module->pending_error, ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
}

void test_fps_audio_playback_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_PLAYBACK_CASE, test_game_shot},
        {TEST_FPS_PLAYBACK_GUARDS, test_guards}
    };
    TestSuiteDesc suite = {TEST_FPS_PLAYBACK_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
