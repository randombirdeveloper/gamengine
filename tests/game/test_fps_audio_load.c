#include "game/test_fps_audio_load.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_audio_defs.h"
#include "game/fps_audio_playback.h"
#include "game/fps_game_module_types.h"
#include "game/test_fps_audio_load_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"

typedef struct AudioLoadFixture {
    TestFpsGpuFixture gpu;
    MockAudioBackend *backend;
    AudioEngine *engine;
} AudioLoadFixture;

static void create_fixture(TestCaseContext *context, AudioLoadFixture *fixture)
{
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture->gpu, context->allocator));
    TEST_CHECK_OK(context, mock_audio_backend_create(context->allocator, &fixture->backend));
    AudioSpec spec = audio_spec_default();
    AudioBackendVTable vtable = mock_audio_backend_vtable();
    TEST_CHECK_OK(context, audio_engine_create(context->allocator, &vtable, fixture->backend, &spec, &fixture->engine));
    static const char *const paths[] = TEST_FPS_AUDIO_LOAD_PATHS;
    static const uint8_t wave[] = TEST_FPS_AUDIO_LOAD_WAVE;
    for (size_t index = INDEX_FIRST; index < sizeof(paths) / sizeof(paths[INDEX_FIRST]); index += INDEX_STEP) {
        TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture->gpu.vfs, string_view_from_cstr(paths[index]), (ByteSpan){wave, sizeof(wave)}));
    }
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture->gpu.vfs, string_view_from_cstr(FPS_AUDIO_MANIFEST_URI),
        (ByteSpan){(const uint8_t *)TEST_FPS_AUDIO_LOAD_MANIFEST, sizeof(TEST_FPS_AUDIO_LOAD_MANIFEST) - SIZE_ONE}));
}

static void destroy_fixture(TestCaseContext *context, AudioLoadFixture *fixture)
{
    TEST_CHECK_OK(context, audio_engine_destroy(fixture->engine));
    TEST_CHECK_OK(context, mock_audio_backend_destroy(fixture->backend));
    test_fps_gpu_fixture_cleanup(&fixture->gpu);
}

static EngineResult load_operation(Allocator *allocator, void *user_data)
{
    AudioLoadFixture *fixture = user_data;
    FpsGameModule module = {0};
    module.allocator = allocator;
    module.audio_engine = fixture->engine;
    module.vfs = &fixture->gpu.vfs;
    EngineResult status = fps_audio_playback_load(&module);
    fps_audio_playback_shutdown(&module);
    return status;
}

static void test_load(TestCaseContext *context)
{
    AudioLoadFixture fixture = {0};
    create_fixture(context, &fixture);
    TEST_CHECK_OK(context, load_operation(context->allocator, &fixture));
    TEST_CHECK_U64_EQ(context, audio_mixer_active_voice_count(audio_engine_mixer(fixture.engine)), SIZE_ZERO);
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.gpu.vfs, string_view_from_cstr(FPS_AUDIO_MANIFEST_URI),
        (ByteSpan){(const uint8_t *)TEST_FPS_AUDIO_LOAD_BAD_MANIFEST, sizeof(TEST_FPS_AUDIO_LOAD_BAD_MANIFEST) - SIZE_ONE}));
    TEST_CHECK_TRUE(context, load_operation(context->allocator, &fixture) != ENGINE_RESULT_OK);
    TEST_CHECK_U64_EQ(context, audio_mixer_active_voice_count(audio_engine_mixer(fixture.engine)), SIZE_ZERO);
    destroy_fixture(context, &fixture);
}

static void test_oom(TestCaseContext *context)
{
    AudioLoadFixture fixture = {0};
    create_fixture(context, &fixture);
    fixture_memory_run_oom_sweep(context, load_operation, &fixture, TEST_GPU_FIXTURE_OOM_LIMIT);
    destroy_fixture(context, &fixture);
}

void test_fps_audio_load_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_AUDIO_LOAD_CASE, test_load}, {TEST_FPS_AUDIO_LOAD_OOM, test_oom}};
    TestSuiteDesc suite = {TEST_FPS_AUDIO_LOAD_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
