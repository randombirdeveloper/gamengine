#include "game/test_fps_feedback_events.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_feedback_events.h"
#include "game/test_fps_feedback_events_defs.h"
#include "game/test_fps_gpu_fixture.h"

static void test_stream(TestCaseContext *context)
{
    const FpsFeedbackConfig config = TEST_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(context, fps_feedback_create(context->allocator, &config, &stream));
    FpsFeedbackWriter writer = {0};
    for (uint32_t round = U32_ZERO; round < TEST_FEEDBACK_ROUNDS; round += U32_ONE) {
        FpsFeedbackBatch batch = {(uint64_t)round + U64_ONE, U32_ONE, config.per_tick};
        TEST_CHECK_OK(context, fps_feedback_begin(stream, &batch, &writer));
        for (size_t index = INDEX_FIRST; index < config.per_tick; index += INDEX_STEP) {
            TEST_CHECK_OK(context, fps_feedback_emit_audio(&writer, FPS_AUDIO_EVENT_RIFLE_SHOT, vec3_zero()));
        }
        TEST_CHECK_RESULT(context, fps_feedback_emit_audio(&writer, FPS_AUDIO_EVENT_RIFLE_SHOT, vec3_zero()), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
        TEST_CHECK_RESULT(context, fps_feedback_begin(stream, &batch, &writer), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
        for (uint32_t consumer = U32_ZERO; consumer < FPS_FEEDBACK_CONSUMER_COUNT; consumer += U32_ONE) {
            for (size_t index = INDEX_FIRST; index < config.per_tick; index += INDEX_STEP) {
                FpsFeedbackEvent event = {0};
                bool available = false;
                TEST_CHECK_OK(context, fps_feedback_next(stream, (FpsFeedbackConsumer)consumer, &event, &available));
                TEST_CHECK_TRUE(context, available);
                TEST_CHECK_U64_EQ(context, event.sequence, (uint64_t)round * config.per_tick + index + U64_ONE);
                TEST_CHECK_U64_EQ(context, event.tick, (uint64_t)round + U64_ONE);
            }
            FpsFeedbackEvent event = {0};
            bool available = true;
            TEST_CHECK_OK(context, fps_feedback_next(stream, (FpsFeedbackConsumer)consumer, &event, &available));
            TEST_CHECK_FALSE(context, available);
        }
    }
    TEST_CHECK_OK(context, fps_feedback_reset(stream, U32_TWO));
    TEST_CHECK_RESULT(context, fps_feedback_emit_audio(&writer, FPS_AUDIO_EVENT_RIFLE_SHOT, vec3_zero()), ENGINE_RESULT_ERR_STALE_HANDLE);
    FpsFeedbackEvent event = {0};
    bool available = false;
    TEST_CHECK_RESULT(context, fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_COUNT, &event, &available), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_feedback_begin(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_feedback_emit(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_feedback_reset(NULL, U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsGameInput input = {.fire = true, .switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(context, fps_game_restart(game));
    FpsFeedbackBatch next = {U64_ONE, U32_TWO, config.per_tick};
    TEST_CHECK_OK(context, fps_feedback_begin(stream, &next, &writer));
    writer.remaining = SIZE_ZERO;
    TEST_CHECK_RESULT(context, fps_game_update(game, &input, FPS_F32_ONE, &writer), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_U32_EQ(context, game->weapons.slots[FPS_WEAPON_AK47].current_mag, FPS_AK47_MAG_CAP);
    TEST_CHECK_U64_EQ(context, game->tick, U64_ZERO);
    TEST_CHECK_OK(context, fps_game_destroy(game));
    TEST_CHECK_OK(context, fps_feedback_destroy(stream));
}

static EngineResult create_oom(Allocator *allocator, void *user_data)
{
    (void)user_data;
    const FpsFeedbackConfig config = TEST_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    EngineResult status = fps_feedback_create(allocator, &config, &stream);
    if (stream != NULL) { engine_result_ignore(fps_feedback_destroy(stream)); }
    return status;
}

static EngineResult load_oom(Allocator *allocator, void *user_data)
{
    TestFpsGpuFixture *fixture = user_data;
    FpsFeedbackConfig config = {0};
    return fps_feedback_config_load(allocator, &fixture->vfs, &config);
}

static void test_failures(TestCaseContext *context)
{
    fixture_memory_run_oom_sweep(context, create_oom, NULL, TEST_FEEDBACK_OOM_LIMIT);
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    fixture_memory_run_oom_sweep(context, load_oom, &fixture, TEST_FEEDBACK_OOM_LIMIT);
    FpsFeedbackConfig config = TEST_FEEDBACK_CONFIG;
    config.capacity = SIZE_ZERO;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_RESULT(context, fps_feedback_create(context->allocator, &config, &stream), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_feedback_create(NULL, &config, &stream), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_feedback_config_load(NULL, &fixture.vfs, &config), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_feedback_events_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FEEDBACK_CASE, test_stream}, {TEST_FEEDBACK_OOM, test_failures}};
    TestSuiteDesc suite = {TEST_FEEDBACK_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
