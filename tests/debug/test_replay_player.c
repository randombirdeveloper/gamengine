#include "debug/test_replay_player.h"
#include <string.h>
#include "debug/replay_player.h"
#include "debug/replay_recorder.h"
#include "debug/test_replay_player_defs.h"
#include "framework/test_assertions.h"
#include "math/random_pcg.h"
#include "math/vec2.h"

typedef struct MockReplaySimEntity {
    Vec2 pos;
    Vec2 vel;
} MockReplaySimEntity;

static uint64_t run_sim_record(
    Allocator *allocator,
    void **out_buf,
    size_t *out_size)
{
    Pcg32 rng;
    pcg32_init(&rng, TEST_PLAYER_SEED, TEST_PLAYER_SEED);

    MockReplaySimEntity entities[TEST_PLAYER_ENTITY_COUNT];
    for (uint32_t i = TEST_PLAYER_U32_ZERO; i < TEST_PLAYER_ENTITY_COUNT; ++i) {
        entities[i].pos = vec2_create((float)i, (float)i);
        entities[i].vel = vec2_create(TEST_PLAYER_INIT_VEL_X, TEST_PLAYER_INIT_VEL_Y);
    }

    ReplayRecorder recorder;
    engine_result_ignore(replay_recorder_init(&recorder, allocator, TEST_PLAYER_SEED, TEST_PLAYER_INIT_CAP));

    uint64_t state_hash = (uint64_t)TEST_PLAYER_U32_ZERO;

    for (uint32_t t = TEST_PLAYER_U32_ZERO; t < TEST_PLAYER_TICK_COUNT; ++t) {
        if ((t % TEST_PLAYER_EVENT_INTERVAL) == TEST_PLAYER_U32_ZERO) {
            PlatformEvent ev = {
                .type = PLATFORM_EVENT_KEY_DOWN,
                .timestamp_ticks = (uint64_t)t,
                .data.key.scancode = (PlatformScancode)pcg32_next_u32_bounded(&rng, TEST_PLAYER_MOD_100)
            };
            engine_result_ignore(replay_recorder_record_tick(&recorder, (uint64_t)t, &ev, TEST_PLAYER_U32_ONE));
            entities[TEST_PLAYER_U32_ZERO].vel.x += (float)(ev.data.key.scancode % TEST_PLAYER_MOD_5);
        }

        for (uint32_t i = TEST_PLAYER_U32_ZERO; i < TEST_PLAYER_ENTITY_COUNT; ++i) {
            entities[i].pos = vec2_add(entities[i].pos, vec2_scale(entities[i].vel, TEST_PLAYER_DT));
        }

        state_hash = replay_compute_state_hash(state_hash, entities, sizeof(entities));
    }

    engine_result_ignore(replay_recorder_serialize(&recorder, allocator, out_buf, out_size));
    engine_result_ignore(replay_recorder_cleanup(&recorder));
    return state_hash;
}

static uint64_t run_sim_replay(
    Allocator *allocator,
    const void *buf,
    size_t size)
{
    ReplayPlayer player;
    engine_result_ignore(replay_player_init(&player, allocator));
    engine_result_ignore(replay_player_load(&player, buf, size));

    uint64_t seed = replay_player_get_initial_seed(&player);
    Pcg32 rng;
    pcg32_init(&rng, seed, seed);

    MockReplaySimEntity entities[TEST_PLAYER_ENTITY_COUNT];
    for (uint32_t i = TEST_PLAYER_U32_ZERO; i < TEST_PLAYER_ENTITY_COUNT; ++i) {
        entities[i].pos = vec2_create((float)i, (float)i);
        entities[i].vel = vec2_create(TEST_PLAYER_INIT_VEL_X, TEST_PLAYER_INIT_VEL_Y);
    }

    uint64_t state_hash = (uint64_t)TEST_PLAYER_U32_ZERO;

    for (uint32_t t = TEST_PLAYER_U32_ZERO; t < TEST_PLAYER_TICK_COUNT; ++t) {
        const PlatformEvent *events = NULL;
        uint32_t event_count = TEST_PLAYER_U32_ZERO;
        engine_result_ignore(replay_player_poll_tick(&player, (uint64_t)t, &events, &event_count));

        if (event_count > TEST_PLAYER_U32_ZERO && events != NULL) {
            entities[TEST_PLAYER_U32_ZERO].vel.x += (float)(events[TEST_PLAYER_U32_ZERO].data.key.scancode % TEST_PLAYER_MOD_5);
        }

        for (uint32_t i = TEST_PLAYER_U32_ZERO; i < TEST_PLAYER_ENTITY_COUNT; ++i) {
            entities[i].pos = vec2_add(entities[i].pos, vec2_scale(entities[i].vel, TEST_PLAYER_DT));
        }

        state_hash = replay_compute_state_hash(state_hash, entities, sizeof(entities));
    }

    engine_result_ignore(replay_player_cleanup(&player));
    return state_hash;
}

static void test_replay_player_init_cleanup_fn(TestCaseContext *ctx)
{
    ReplayPlayer player;
    TEST_CHECK_OK(ctx, replay_player_init(&player, ctx->allocator));
    TEST_CHECK_TRUE(ctx, replay_player_is_finished(&player));
    TEST_CHECK_U32_EQ(ctx, replay_player_get_tick_count(&player), TEST_PLAYER_U32_ZERO);
    TEST_CHECK_OK(ctx, replay_player_cleanup(&player));
}

static void test_replay_player_corrupt_stream_fn(TestCaseContext *ctx)
{
    ReplayPlayer player;
    TEST_CHECK_OK(ctx, replay_player_init(&player, ctx->allocator));

    uint8_t garbage[TEST_PLAYER_GARBAGE_SIZE];
    memset(garbage, (int)TEST_PLAYER_GARBAGE_BYTE, sizeof(garbage));
    TEST_CHECK_RESULT(ctx, replay_player_load(&player, garbage, sizeof(garbage)), ENGINE_RESULT_ERR_CORRUPT_STATE);

    TEST_CHECK_OK(ctx, replay_player_cleanup(&player));
}

static void test_replay_player_bit_exact_fn(TestCaseContext *ctx)
{
    void *buf = NULL;
    size_t size = (size_t)TEST_PLAYER_U32_ZERO;
    uint64_t hash_run1 = run_sim_record(ctx->allocator, &buf, &size);
    TEST_CHECK_NOT_NULL(ctx, buf);
    TEST_CHECK_TRUE(ctx, size > (size_t)TEST_PLAYER_U32_ZERO);

    uint64_t hash_run2 = run_sim_replay(ctx->allocator, buf, size);
    TEST_CHECK_U64_EQ(ctx, hash_run1, hash_run2);

    engine_result_ignore(allocator_free(ctx->allocator, buf, size));
}

static void test_replay_player_invalid_args_fn(TestCaseContext *ctx)
{
    ReplayPlayer player;
    TEST_CHECK_RESULT(ctx, replay_player_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_player_init(&player, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_player_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_player_load(NULL, NULL, (size_t)TEST_PLAYER_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_player_poll_tick(NULL, (uint64_t)TEST_PLAYER_U32_ZERO, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_replay_player_register_suite(TestRunner *runner)
{
    static const TestCaseDesc CASES[] = {
        { TEST_CASE_PLAYER_INIT_CLEANUP, test_replay_player_init_cleanup_fn },
        { TEST_CASE_PLAYER_CORRUPT_STREAM, test_replay_player_corrupt_stream_fn },
        { TEST_CASE_PLAYER_BIT_EXACT, test_replay_player_bit_exact_fn },
        { TEST_CASE_PLAYER_INVALID_ARGS, test_replay_player_invalid_args_fn }
    };

    static const TestSuiteDesc SUITE = {
        .suite_name = TEST_SUITE_REPLAY_PLAYER,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[TEST_PLAYER_U32_ZERO])
    };

    engine_result_ignore(test_runner_register_suite(runner, &SUITE));
}
