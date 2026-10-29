#include "debug/test_replay_recorder.h"
#include <string.h>
#include "debug/replay_recorder.h"
#include "debug/test_replay_recorder_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"

static void test_replay_recorder_init_cleanup_fn(TestCaseContext *ctx)
{
    ReplayRecorder rec;
    TEST_CHECK_OK(ctx, replay_recorder_init(&rec, ctx->allocator, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP));
    TEST_CHECK_NOT_NULL(ctx, rec.ticks);
    TEST_CHECK_U32_EQ(ctx, rec.tick_count, TEST_RECORDER_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, rec.tick_capacity, TEST_RECORDER_INIT_CAP);
    TEST_CHECK_OK(ctx, replay_recorder_cleanup(&rec));
    TEST_CHECK_NULL(ctx, rec.ticks);
}

static void test_replay_recorder_record_grow_fn(TestCaseContext *ctx)
{
    ReplayRecorder rec;
    TEST_CHECK_OK(ctx, replay_recorder_init(&rec, ctx->allocator, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP));

    PlatformEvent ev = {
        .type = PLATFORM_EVENT_KEY_DOWN,
        .timestamp_ticks = (uint64_t)TEST_RECORDER_U32_ZERO,
        .data.key.scancode = (PlatformScancode)TEST_RECORDER_SCANCODE
    };

    for (uint32_t i = TEST_RECORDER_U32_ZERO; i < TEST_RECORDER_EXTRA_TICKS; ++i) {
        ev.timestamp_ticks = (uint64_t)i;
        TEST_CHECK_OK(ctx, replay_recorder_record_tick(&rec, (uint64_t)i, &ev, TEST_RECORDER_U32_ONE));
    }

    TEST_CHECK_U32_EQ(ctx, rec.tick_count, TEST_RECORDER_EXTRA_TICKS);
    TEST_CHECK_TRUE(ctx, rec.tick_capacity >= TEST_RECORDER_EXTRA_TICKS);
    TEST_CHECK_OK(ctx, replay_recorder_cleanup(&rec));
}

static void test_replay_recorder_serialize_fn(TestCaseContext *ctx)
{
    ReplayRecorder rec;
    TEST_CHECK_OK(ctx, replay_recorder_init(&rec, ctx->allocator, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP));

    PlatformEvent ev = {
        .type = PLATFORM_EVENT_KEY_DOWN,
        .timestamp_ticks = (uint64_t)TEST_RECORDER_U32_ZERO,
        .data.key.scancode = (PlatformScancode)TEST_RECORDER_SCANCODE
    };
    TEST_CHECK_OK(ctx, replay_recorder_record_tick(&rec, (uint64_t)TEST_RECORDER_U32_ZERO, &ev, TEST_RECORDER_U32_ONE));

    void *buf = NULL;
    size_t size = (size_t)TEST_RECORDER_U32_ZERO;
    TEST_CHECK_OK(ctx, replay_recorder_serialize(&rec, ctx->allocator, &buf, &size));
    TEST_CHECK_NOT_NULL(ctx, buf);
    TEST_CHECK_TRUE(ctx, size > sizeof(ReplayHeader));

    ReplayHeader *hdr = (ReplayHeader *)buf;
    TEST_CHECK_U32_EQ(ctx, hdr->version, REPLAY_FORMAT_VERSION);
    TEST_CHECK_U32_EQ(ctx, hdr->tick_count, TEST_RECORDER_U32_ONE);
    TEST_CHECK_U64_EQ(ctx, hdr->initial_seed, TEST_RECORDER_SEED);

    engine_result_ignore(allocator_free(ctx->allocator, buf, size));
    TEST_CHECK_OK(ctx, replay_recorder_cleanup(&rec));
}

static void test_replay_recorder_invalid_args_fn(TestCaseContext *ctx)
{
    ReplayRecorder rec;
    TEST_CHECK_RESULT(ctx, replay_recorder_init(NULL, ctx->allocator, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_recorder_init(&rec, NULL, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_recorder_init(&rec, ctx->allocator, TEST_RECORDER_SEED, TEST_RECORDER_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_recorder_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_recorder_record_tick(NULL, (uint64_t)TEST_RECORDER_U32_ZERO, NULL, TEST_RECORDER_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, replay_recorder_serialize(NULL, ctx->allocator, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_replay_recorder_oom_fn(TestCaseContext *ctx)
{
    FailingAllocator failing;
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failing, ctx->allocator, TEST_RECORDER_FAIL_CALL, TEST_RECORDER_FAIL_SUBSEQ, &fail_alloc));

    ReplayRecorder rec;
    EngineResult res = replay_recorder_init(&rec, fail_alloc, TEST_RECORDER_SEED, TEST_RECORDER_INIT_CAP);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);
}

void test_replay_recorder_register_suite(TestRunner *runner)
{
    static const TestCaseDesc CASES[] = {
        { TEST_CASE_RECORDER_INIT_CLEANUP, test_replay_recorder_init_cleanup_fn },
        { TEST_CASE_RECORDER_RECORD_GROW, test_replay_recorder_record_grow_fn },
        { TEST_CASE_RECORDER_SERIALIZE, test_replay_recorder_serialize_fn },
        { TEST_CASE_RECORDER_INVALID_ARGS, test_replay_recorder_invalid_args_fn },
        { TEST_CASE_RECORDER_OOM, test_replay_recorder_oom_fn }
    };

    static const TestSuiteDesc SUITE = {
        .suite_name = TEST_SUITE_REPLAY_RECORDER,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[TEST_RECORDER_U32_ZERO])
    };

    engine_result_ignore(test_runner_register_suite(runner, &SUITE));
}
