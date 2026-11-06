#include "game/test_fps_game.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include <stddef.h>
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/test_fps_game_defs.h"
#include "memory/tracking_allocator.h"

static void test_fps_game_lifecycle_case(TestCaseContext *ctx)
{
    TrackingAllocator tracker;
    Allocator *allocator = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &allocator));

    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(allocator, &game));
    TEST_CHECK_NOT_NULL(ctx, game);
    TEST_CHECK_TRUE(ctx, game->monster_count > 0U);
    TEST_CHECK_FALSE(ctx, game->is_game_over);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
    TEST_CHECK_U64_EQ(ctx, tracker.stats.active_allocation_count, 0ULL);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracker.stats.active_allocated_bytes, 0ULL);
}

static void test_fps_game_loop_case(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));

    TEST_CHECK_OK(ctx, fps_game_update(game, &(FpsGameInput){.move_forward = FPS_F32_ONE, .move_strafe = FPS_F32_ZERO, .look_yaw_degrees = FPS_F32_ZERO, .look_pitch_degrees = FPS_F32_ZERO, .sprint = false, .jump = false, .fire = false, .reload = false, .switch_slot = FPS_WEAPON_AK47}, 0.016f, NULL));
    TEST_CHECK_TRUE(ctx, game->player.is_moving);

    TEST_CHECK_OK(ctx, fps_game_update(game, &(FpsGameInput){.move_forward = FPS_F32_ZERO, .move_strafe = FPS_F32_ZERO, .look_yaw_degrees = FPS_F32_ZERO, .look_pitch_degrees = FPS_F32_ZERO, .sprint = false, .jump = false, .fire = true, .reload = false, .switch_slot = FPS_WEAPON_AK47}, 0.016f, NULL));
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_AK47].current_mag < FPS_AK47_MAG_CAP);

    TEST_CHECK_OK(ctx, fps_game_restart(game));
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_AK47].current_mag, FPS_AK47_MAG_CAP);
    TEST_CHECK_FALSE(ctx, game->is_paused);
    game->weapons.slots[FPS_WEAPON_P90].is_unlocked = false;
    TEST_CHECK_OK(ctx, fps_game_update(game, &(FpsGameInput){.switch_slot = FPS_WEAPON_P90}, 0.016f, NULL));
    TEST_CHECK_U32_EQ(ctx, game->weapons.active_slot, FPS_WEAPON_AK47);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_fps_game_audio_poll_case(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    const FpsFeedbackConfig config = FIXTURE_FPS_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(ctx, fps_feedback_create(ctx->allocator, &config, &stream));
    FpsFeedbackBatch batch = {U64_ONE, U32_ONE, config.per_tick};
    FpsFeedbackWriter writer = {0};
    TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));
    FpsGameInput input = {.fire = true, .switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_GAME_DELTA, &writer));
    FpsFeedbackEvent event = {0};
    bool available = false;
    TEST_CHECK_OK(ctx, fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_AUDIO, &event, &available));
    TEST_CHECK_TRUE(ctx, available);
    TEST_CHECK_U32_EQ(ctx, event.audio_event, FPS_AUDIO_EVENT_RIFLE_SHOT);
    TEST_CHECK_OK(ctx, fps_feedback_destroy(stream));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_fps_game_invalid_case(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_RESULT(ctx, fixture_fps_game_create(NULL, &game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fixture_fps_game_create(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_restart(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_update(NULL, &(FpsGameInput){.move_forward = FPS_F32_ZERO, .move_strafe = FPS_F32_ZERO, .look_yaw_degrees = FPS_F32_ZERO, .look_pitch_degrees = FPS_F32_ZERO, .sprint = false, .jump = false, .fire = false, .reload = false, .switch_slot = FPS_WEAPON_AK47}, 0.016f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    TEST_CHECK_RESULT(ctx, fps_game_update(game, &(FpsGameInput){.move_forward = NAN, .move_strafe = FPS_F32_ZERO, .look_yaw_degrees = FPS_F32_ZERO, .look_pitch_degrees = FPS_F32_ZERO, .sprint = false, .jump = false, .fire = false, .reload = false, .switch_slot = FPS_WEAPON_AK47}, FPS_F32_HALF, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    uint32_t previous_count = game->monster_count;
    game->hospital.rooms[FPS_U32_ONE].monster_spawn_count = FPS_MONSTER_MAX_COUNT;
    TEST_CHECK_RESULT(ctx, fps_game_spawn_monsters(game), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_U32_EQ(ctx, game->monster_count, previous_count);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static const TestCaseDesc k_fps_game_cases[] = {
    {TEST_CASE_FPS_GAME_LIFECYCLE, test_fps_game_lifecycle_case},
    {TEST_CASE_FPS_GAME_LOOP, test_fps_game_loop_case},
    {TEST_CASE_FPS_GAME_AUDIO_POLL, test_fps_game_audio_poll_case},
    {TEST_CASE_FPS_GAME_INVALID, test_fps_game_invalid_case}
};

static const TestSuiteDesc k_fps_game_suite = {
    TEST_FPS_GAME_SUITE_NAME,
    k_fps_game_cases,
    sizeof(k_fps_game_cases) / sizeof(k_fps_game_cases[0])
};

void test_fps_game_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_game_suite);
}
