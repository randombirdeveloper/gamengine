#include "core/test_hash_fnv1a.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "core/hash_fnv1a_defs.h"
#include "core/string_view.h"
#include "core/test_hash_fnv1a_defs.h"
#include "framework/test_assertions.h"

static void test_empty_and_null_basis(TestCaseContext *ctx)
{
    StringView empty_sv = string_view_empty();

    TEST_CHECK_U32_EQ(ctx, hash_fnv1a32_bytes(NULL, SIZE_ZERO), HASH_FNV1A32_OFFSET_BASIS);
    TEST_CHECK_U32_EQ(ctx, hash_fnv1a32_bytes(NULL, TEST_FNV_FAKE_NONZERO_LEN), HASH_FNV1A32_OFFSET_BASIS);
    TEST_CHECK_U64_EQ(ctx, hash_fnv1a64_bytes(NULL, SIZE_ZERO), HASH_FNV1A64_OFFSET_BASIS);
    TEST_CHECK_U64_EQ(ctx, hash_fnv1a64_bytes(NULL, TEST_FNV_FAKE_NONZERO_LEN), HASH_FNV1A64_OFFSET_BASIS);

    TEST_CHECK_U32_EQ(ctx, hash_fnv1a32_string_view(empty_sv), HASH_FNV1A32_OFFSET_BASIS);
    TEST_CHECK_U64_EQ(ctx, hash_fnv1a64_string_view(empty_sv), HASH_FNV1A64_OFFSET_BASIS);
}

static void test_canonical_vectors(TestCaseContext *ctx)
{
    StringView sv_a = string_view_from_cstr(TEST_FNV_INPUT_SINGLE_A);
    StringView sv_foobar = string_view_from_cstr(TEST_FNV_INPUT_FOOBAR);

    TEST_CHECK_U32_EQ(ctx, hash_fnv1a32_string_view(sv_a), TEST_FNV32_EXPECTED_A);
    TEST_CHECK_U32_EQ(ctx, hash_fnv1a32_string_view(sv_foobar), TEST_FNV32_EXPECTED_FOOBAR);
    TEST_CHECK_U64_EQ(ctx, hash_fnv1a64_string_view(sv_foobar), TEST_FNV64_EXPECTED_FOOBAR);
    TEST_CHECK_TRUE(ctx, hash_fnv1a64_string_view(sv_a) != hash_fnv1a64_string_view(sv_foobar));
}

static const TestCaseDesc k_hash_fnv1a_cases[] = {
    {TEST_CASE_FNV1A_EMPTY_AND_NULL, test_empty_and_null_basis},
    {TEST_CASE_FNV1A_CANONICAL_VECTORS, test_canonical_vectors}
};

void test_hash_fnv1a_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_HASH_FNV1A_SUITE_NAME;
    suite.cases = k_hash_fnv1a_cases;
    suite.case_count = sizeof(k_hash_fnv1a_cases) / sizeof(k_hash_fnv1a_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
