#include "integration/test_headless_platform_input_audio.h"
#include <string.h>
#include "audio/audio_backend.h"
#include "audio/audio_engine.h"
#include "audio/audio_spatial3d.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_context.h"
#include "input/input_manager.h"
#include "integration/test_headless_platform_input_audio_defs.h"
#include "platform/backend_mock/mock_platform_backend.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"
#include "platform/platform_window.h"
#include "vfs/vfs_context.h"

static EngineResult full_pipeline_oom_op(Allocator *allocator, void *user_data)
{
    VfsContext *vfs = (VfsContext *)user_data;
    MockPlatformBackend *mock_plat = NULL;
    MockAudioBackend *mock_audio = NULL;
    PlatformWindow window = {0};
    InputManager *input = NULL;
    AudioEngine *audio = NULL;
    AudioSpec spec = audio_spec_default();
    PlatformWindowConfig win_cfg = platform_window_config_default();
    PlatformBackendVTable plat_vt = {0};
    AudioBackendVTable audio_vt = {0};
    EngineResult status = ENGINE_RESULT_OK;

    status = mock_platform_backend_create(allocator, &mock_plat);
    if (status == ENGINE_RESULT_OK) {
        status = mock_audio_backend_create(allocator, &mock_audio);
    }
    if (status == ENGINE_RESULT_OK) {
        plat_vt = mock_platform_backend_vtable();
        status = platform_window_create(&plat_vt, mock_plat, &win_cfg, &window);
    }
    if (status == ENGINE_RESULT_OK) {
        status = input_manager_create(
            allocator, vfs, string_view_from_cstr(TEST_INT_PLAT_VFS_INPUT_CFG), &input);
    }
    if (status == ENGINE_RESULT_OK) {
        audio_vt = mock_audio_backend_vtable();
        status = audio_engine_create(allocator, &audio_vt, mock_audio, &spec, &audio);
    }
    if (audio != NULL) {
        engine_result_ignore(audio_engine_destroy(audio));
    }
    if (input != NULL) {
        engine_result_ignore(input_manager_destroy(input));
    }
    if (window.is_open) {
        engine_result_ignore(platform_window_destroy(&window));
    }
    if (mock_audio != NULL) {
        engine_result_ignore(mock_audio_backend_destroy(mock_audio));
    }
    if (mock_plat != NULL) {
        engine_result_ignore(mock_platform_backend_destroy(mock_plat));
    }
    return status;
}

static void test_events_to_actions_and_spatial_sound(TestCaseContext *ctx)
{
    FixtureDataTriad triad = {0};
    MockPlatformBackend *mock_plat = NULL;
    MockAudioBackend *mock_audio = NULL;
    PlatformWindow window = {0};
    InputManager *input = NULL;
    AudioEngine *audio = NULL;
    PlatformBackendVTable plat_vt = {0};
    AudioBackendVTable audio_vt = {0};
    AudioSpec spec = audio_spec_default();
    PlatformWindowConfig win_cfg = platform_window_config_default();
    PlatformEvent synthetic = {0};
    PlatformEvent polled[PLATFORM_EVENT_QUEUE_CAPACITY] = {0};
    size_t polled_count = SIZE_ZERO;
    StringId jump_id = U32_ZERO;
    StringId move_2d_id = U32_ZERO;
    StringId move_3d_id = U32_ZERO;
    float az = FLOAT_ZERO;
    float pcm[TEST_INT_PLAT_SAMPLE_COUNT] = {0};
    AudioSpatialEmitter emitter = audio_spatial_emitter_default();
    Handle voice = {0};
    StringView prompt = {0};
    InputBinding jump_bind = {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_SPACE, INPUT_AXIS_MAX};
    Axis2DDesc move_2d_desc = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_D, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX}};
    Axis3DDesc move_3d_desc = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_D, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_E, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_Q, INPUT_AXIS_MAX}};

    for (size_t i = INDEX_FIRST; i < TEST_INT_PLAT_SAMPLE_COUNT; i += INDEX_STEP) {
        pcm[i] = TEST_INT_PLAT_SAMPLE_VAL;
    }
    emitter.pos_x = TEST_INT_PLAT_EMITTER_X;
    emitter.pos_z = TEST_INT_PLAT_EMITTER_Z;

    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    TEST_CHECK_OK(ctx, mock_platform_backend_create(ctx->allocator, &mock_plat));
    TEST_CHECK_OK(ctx, mock_audio_backend_create(ctx->allocator, &mock_audio));

    plat_vt = mock_platform_backend_vtable();
    TEST_CHECK_OK(ctx, platform_window_create(&plat_vt, mock_plat, &win_cfg, &window));

    TEST_CHECK_OK(
        ctx,
        input_manager_create(
            ctx->allocator, &triad.vfs, string_view_from_cstr(TEST_INT_PLAT_VFS_INPUT_CFG), &input));

    audio_vt = mock_audio_backend_vtable();
    TEST_CHECK_OK(ctx, audio_engine_create(ctx->allocator, &audio_vt, mock_audio, &spec, &audio));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_action(
            input_manager_action_map(input), string_view_from_cstr(TEST_INT_PLAT_STR_JUMP),
            &jump_bind, &jump_id));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_axis_2d(
            input_manager_action_map(input), string_view_from_cstr(TEST_INT_PLAT_STR_MOVE),
            &move_2d_desc, &move_2d_id));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_axis_3d(
            input_manager_action_map(input), string_view_from_cstr(TEST_INT_PLAT_STR_MOVE3D),
            &move_3d_desc, &move_3d_id));

    synthetic.type = PLATFORM_EVENT_KEY_DOWN;
    synthetic.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    TEST_CHECK_OK(ctx, mock_platform_backend_push_event(mock_plat, &synthetic));

    synthetic.data.key.scancode = PLATFORM_SCANCODE_E;
    TEST_CHECK_OK(ctx, mock_platform_backend_push_event(mock_plat, &synthetic));

    input_manager_new_frame(input);
    TEST_CHECK_OK(
        ctx, platform_window_poll_events(&window, polled, PLATFORM_EVENT_QUEUE_CAPACITY, &polled_count));
    for (size_t i = INDEX_FIRST; i < polled_count; i += INDEX_STEP) {
        input_manager_process_event(input, &polled[i]);
    }

    TEST_CHECK_TRUE(ctx, input_manager_is_action_down(input, jump_id));
    Vec3 spatial_axis = {0};
    input_manager_get_axis_3d(input, move_3d_id, &spatial_axis);
    az = spatial_axis.z;
    TEST_CHECK_TRUE(ctx, az > INPUT_AXIS_ZERO);

    TEST_CHECK_OK(
        ctx,
        audio_engine_play_spatial(
            audio, pcm, TEST_INT_PLAT_SAMPLE_COUNT, AUDIO_BUS_SFX, &emitter, AUDIO_VOLUME_MAX, true, &voice));
    audio_engine_update(audio);
    TEST_CHECK_TRUE(ctx, mock_audio_backend_submitted_frame_count(mock_audio) > SIZE_ZERO);

    float left_sample = mock_audio_backend_get_sample(mock_audio, INDEX_FIRST);
    float right_sample = mock_audio_backend_get_sample(mock_audio, SIZE_ONE);
    TEST_CHECK_TRUE(ctx, right_sample > left_sample);

    TEST_CHECK_OK(
        ctx,
        input_manager_get_action_prompt(
            input, triad.i18n, string_view_from_cstr(TEST_INT_PLAT_KEY_SPACE_PROMPT), &prompt));
    TEST_CHECK_STR_VIEW_EQ(ctx, prompt, string_view_from_cstr(TEST_INT_PLAT_PROMPT_TR));

    TEST_CHECK_OK(ctx, i18n_set_active_locale(triad.i18n, string_view_from_cstr(TEST_INT_PLAT_LOCALE_EN)));
    TEST_CHECK_OK(
        ctx,
        input_manager_get_action_prompt(
            input, triad.i18n, string_view_from_cstr(TEST_INT_PLAT_KEY_SPACE_PROMPT), &prompt));
    TEST_CHECK_STR_VIEW_EQ(ctx, prompt, string_view_from_cstr(TEST_INT_PLAT_PROMPT_EN));

    audio_engine_stop(audio, voice);
    TEST_CHECK_OK(ctx, audio_engine_destroy(audio));
    TEST_CHECK_OK(ctx, input_manager_destroy(input));
    TEST_CHECK_OK(ctx, platform_window_destroy(&window));
    TEST_CHECK_OK(ctx, mock_audio_backend_destroy(mock_audio));
    TEST_CHECK_OK(ctx, mock_platform_backend_destroy(mock_plat));
    fixture_data_triad_destroy(&triad);
}

static void test_full_pipeline_oom_sweep(TestCaseContext *ctx)
{
    FixtureDataTriad triad = {0};
    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    fixture_memory_run_oom_sweep(ctx, full_pipeline_oom_op, &triad.vfs, TEST_INT_PLAT_OOM_MAX_CALLS);
    fixture_data_triad_destroy(&triad);
}

static const TestCaseDesc k_int_plat_cases[] = {
    {TEST_CASE_INT_PLAT_PIPELINE, test_events_to_actions_and_spatial_sound},
    {TEST_CASE_INT_PLAT_OOM_SWEEP, test_full_pipeline_oom_sweep}};

void test_headless_platform_input_audio_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_INT_PLAT_SUITE_NAME;
    suite.cases = k_int_plat_cases;
    suite.case_count = sizeof(k_int_plat_cases) / sizeof(k_int_plat_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
