#include "debug/test_replay_semantic.h"
#include <string.h>
#include "debug/replay_semantic.h"
#include "debug/test_replay_semantic_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_record(TestCaseContext *ctx)
{
    ReplaySemanticStream stream;
    TEST_CHECK_OK(ctx, replay_semantic_stream_init(
        &stream, ctx->allocator,
        TEST_REPLAY_HASH_PROJ, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG,
        TEST_REPLAY_SEED));

    TEST_CHECK_U32_EQ(ctx, stream.header.action_count, 0u);
    TEST_CHECK_U32_EQ(ctx, stream.header.sync_count, 0u);

    for (uint32_t i = 0u; i < 100u; i += 1u) {
        TEST_CHECK_OK(ctx, replay_semantic_stream_record_action(
            &stream, (uint64_t)i, REPLAY_ACTION_MOVE, 1.0f, 0.0f));
    }
    TEST_CHECK_U32_EQ(ctx, stream.header.action_count, 100u);

    for (uint32_t i = 0u; i < 10u; i += 1u) {
        TEST_CHECK_OK(ctx, replay_semantic_stream_record_sync(
            &stream, (uint64_t)(i * 10u), (uint64_t)(0xcafe0000u + i)));
    }
    TEST_CHECK_U32_EQ(ctx, stream.header.sync_count, 10u);

    TEST_CHECK_OK(ctx, replay_semantic_stream_cleanup(&stream));
}

static void test_serialize_deserialize(TestCaseContext *ctx)
{
    ReplaySemanticStream orig;
    TEST_CHECK_OK(ctx, replay_semantic_stream_init(
        &orig, ctx->allocator,
        TEST_REPLAY_HASH_PROJ, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG,
        TEST_REPLAY_SEED));

    TEST_CHECK_OK(ctx, replay_semantic_stream_record_action(&orig, 1ULL, REPLAY_ACTION_FIRE, 0.0f, 0.0f));
    TEST_CHECK_OK(ctx, replay_semantic_stream_record_action(&orig, 1ULL, REPLAY_ACTION_LOOK, 0.5f, -0.2f));
    TEST_CHECK_OK(ctx, replay_semantic_stream_record_sync(&orig, 1ULL, 0x12345678ULL));

    void *buf = NULL;
    size_t size = 0u;
    TEST_CHECK_OK(ctx, replay_semantic_stream_serialize(&orig, ctx->allocator, &buf, &size));
    TEST_CHECK_TRUE(ctx, buf != NULL);
    TEST_CHECK_TRUE(ctx, size > 0u);

    ReplaySemanticStream loaded;
    TEST_CHECK_OK(ctx, replay_semantic_stream_deserialize(&loaded, ctx->allocator, buf, size));
    TEST_CHECK_U32_EQ(ctx, loaded.header.action_count, 2u);
    TEST_CHECK_U32_EQ(ctx, loaded.header.sync_count, 1u);
    TEST_CHECK_U64_EQ(ctx, loaded.header.project_hash, TEST_REPLAY_HASH_PROJ);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, buf, size));
    TEST_CHECK_OK(ctx, replay_semantic_stream_cleanup(&orig));
    TEST_CHECK_OK(ctx, replay_semantic_stream_cleanup(&loaded));
}

static void test_poll_and_verify_sync(TestCaseContext *ctx)
{
    ReplaySemanticStream stream;
    TEST_CHECK_OK(ctx, replay_semantic_stream_init(
        &stream, ctx->allocator,
        TEST_REPLAY_HASH_PROJ, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG,
        TEST_REPLAY_SEED));

    TEST_CHECK_OK(ctx, replay_semantic_stream_record_action(&stream, 5ULL, REPLAY_ACTION_JUMP, 0.0f, 0.0f));
    TEST_CHECK_OK(ctx, replay_semantic_stream_record_action(&stream, 5ULL, REPLAY_ACTION_FIRE, 1.0f, 0.0f));
    TEST_CHECK_OK(ctx, replay_semantic_stream_record_sync(&stream, 5ULL, 0xdeadbeefULL));

    const ReplaySemanticAction *actions = NULL;
    uint32_t count = 0u;

    TEST_CHECK_OK(ctx, replay_semantic_stream_poll_frame(&stream, 4ULL, &actions, &count));
    TEST_CHECK_U32_EQ(ctx, count, 0u);

    TEST_CHECK_OK(ctx, replay_semantic_stream_poll_frame(&stream, 5ULL, &actions, &count));
    TEST_CHECK_U32_EQ(ctx, count, 2u);
    TEST_CHECK_TRUE(ctx, actions != NULL);
    TEST_CHECK_U32_EQ(ctx, actions[0].action_id, REPLAY_ACTION_JUMP);
    TEST_CHECK_U32_EQ(ctx, actions[1].action_id, REPLAY_ACTION_FIRE);

    bool matched = false;
    TEST_CHECK_OK(ctx, replay_semantic_stream_verify_sync(&stream, 5ULL, 0xdeadbeefULL, &matched));
    TEST_CHECK_TRUE(ctx, matched);

    TEST_CHECK_OK(ctx, replay_semantic_stream_verify_sync(&stream, 5ULL, 0x1111ULL, &matched));
    TEST_CHECK_FALSE(ctx, matched);

    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_verify_sync(&stream, 99ULL, 0xdeadbeefULL, &matched)));

    TEST_CHECK_OK(ctx, replay_semantic_stream_cleanup(&stream));
}

static void test_environment_validation(TestCaseContext *ctx)
{
    ReplaySemanticStream stream;
    TEST_CHECK_OK(ctx, replay_semantic_stream_init(
        &stream, ctx->allocator,
        TEST_REPLAY_HASH_PROJ, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG,
        TEST_REPLAY_SEED));

    TEST_CHECK_OK(ctx, replay_semantic_stream_validate_environment(
        &stream,
        TEST_REPLAY_HASH_PROJ, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG));

    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_validate_environment(
        &stream,
        0x1ULL, TEST_REPLAY_HASH_MOD,
        TEST_REPLAY_HASH_SCENE, TEST_REPLAY_HASH_CFG)));

    TEST_CHECK_OK(ctx, replay_semantic_stream_cleanup(&stream));
}

static void test_replay_null_guards(TestCaseContext *ctx)
{
    ReplaySemanticStream stream;
    const ReplaySemanticAction *act = NULL;
    uint32_t cnt = 0u;
    bool matched = false;
    void *buf = NULL;
    size_t sz = 0u;

    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_init(NULL, ctx->allocator, 0, 0, 0, 0, 0)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_init(&stream, NULL, 0, 0, 0, 0, 0)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_cleanup(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_record_action(NULL, 0, 0, 0.0f, 0.0f)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_record_sync(NULL, 0, 0)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_serialize(NULL, ctx->allocator, &buf, &sz)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_deserialize(NULL, ctx->allocator, &stream, sizeof(stream))));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_validate_environment(NULL, 0, 0, 0, 0)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_poll_frame(NULL, 0, &act, &cnt)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(replay_semantic_stream_verify_sync(NULL, 0, 0, &matched)));
}

static const TestCaseDesc k_cases[] = {
    {TEST_REPLAY_INIT_AND_RECORD, test_init_and_record},
    {TEST_REPLAY_SERIALIZE_DESERIALIZE, test_serialize_deserialize},
    {TEST_REPLAY_POLL_AND_VERIFY_SYNC, test_poll_and_verify_sync},
    {TEST_REPLAY_ENVIRONMENT_VALIDATION, test_environment_validation},
    {TEST_REPLAY_NULL_GUARDS, test_replay_null_guards}
};

void test_replay_semantic_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_REPLAY_SEMANTIC_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_REPLAY_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
