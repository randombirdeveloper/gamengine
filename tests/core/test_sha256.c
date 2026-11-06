#include "core/test_sha256.h"
#include <string.h>
#include "core/sha256.h"
#include "core/test_sha256_defs.h"
#include "framework/test_assertions.h"

static const uint8_t k_expected_empty[SHA256_DIGEST_SIZE_BYTES] = {
    0xe3u, 0xb0u, 0xc4u, 0x42u, 0x98u, 0xfcu, 0x1cu, 0x14u,
    0x9au, 0xfbu, 0xf4u, 0xc8u, 0x99u, 0x6fu, 0xb9u, 0x24u,
    0x27u, 0xaeu, 0x41u, 0xe4u, 0x64u, 0x9bu, 0x93u, 0x4cu,
    0xa4u, 0x95u, 0x99u, 0x1bu, 0x78u, 0x52u, 0xb8u, 0x55u
};

static const uint8_t k_expected_abc[SHA256_DIGEST_SIZE_BYTES] = {
    0xbau, 0x78u, 0x16u, 0xbfu, 0x8fu, 0x01u, 0xcfu, 0xeau,
    0x41u, 0x41u, 0x40u, 0xdeu, 0x5du, 0xaeu, 0x22u, 0x23u,
    0xb0u, 0x03u, 0x61u, 0xa3u, 0x96u, 0x17u, 0x7au, 0x9cu,
    0xb4u, 0x10u, 0xffu, 0x61u, 0xf2u, 0x00u, 0x15u, 0xadu
};

static void test_sha256_empty_string(TestCaseContext *ctx)
{
    uint8_t digest[SHA256_DIGEST_SIZE_BYTES];
    EngineResult res = sha256_compute("", 0u, digest);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_I64_EQ(ctx, (int64_t)memcmp(digest, k_expected_empty, SHA256_DIGEST_SIZE_BYTES), 0);
}

static void test_sha256_known_abc(TestCaseContext *ctx)
{
    uint8_t digest[SHA256_DIGEST_SIZE_BYTES];
    const char *input = "abc";
    EngineResult res = sha256_compute(input, strlen(input), digest);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_I64_EQ(ctx, (int64_t)memcmp(digest, k_expected_abc, SHA256_DIGEST_SIZE_BYTES), 0);
}

static void test_sha256_incremental_chunks(TestCaseContext *ctx)
{
    Sha256Context sha_ctx;
    TEST_CHECK_OK(ctx, sha256_init(&sha_ctx));
    TEST_CHECK_OK(ctx, sha256_update(&sha_ctx, "a", 1u));
    TEST_CHECK_OK(ctx, sha256_update(&sha_ctx, "bc", 2u));
    uint8_t digest[SHA256_DIGEST_SIZE_BYTES];
    TEST_CHECK_OK(ctx, sha256_final(&sha_ctx, digest));
    TEST_CHECK_I64_EQ(ctx, (int64_t)memcmp(digest, k_expected_abc, SHA256_DIGEST_SIZE_BYTES), 0);
}

static void test_sha256_null_guards(TestCaseContext *ctx)
{
    uint8_t digest[SHA256_DIGEST_SIZE_BYTES];
    TEST_CHECK_TRUE(ctx, engine_result_is_error(sha256_init(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(sha256_update(NULL, "a", 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(sha256_final(NULL, digest)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(sha256_compute(NULL, 10u, digest)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(sha256_compute("a", 1u, NULL)));
}

static const TestCaseDesc k_cases[] = {
    {TEST_SHA256_EMPTY, test_sha256_empty_string},
    {TEST_SHA256_ABC, test_sha256_known_abc},
    {TEST_SHA256_INCREMENTAL, test_sha256_incremental_chunks},
    {TEST_SHA256_NULL_GUARDS, test_sha256_null_guards}
};

void test_sha256_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SHA256_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_SHA256_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
