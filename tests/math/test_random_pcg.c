#include "math/test_random_pcg.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/random_pcg.h"
#include "math/test_random_pcg_defs.h"

static void test_determinism_and_bounds(TestCaseContext *ctx)
{
    Pcg32 rng1 = {0};
    Pcg32 rng2 = {0};

    pcg32_init(&rng1, TEST_PCG_SEED_A, TEST_PCG_SEQ_A);
    pcg32_init(&rng2, TEST_PCG_SEED_A, TEST_PCG_SEQ_A);

    for (size_t i = INDEX_FIRST; i < TEST_PCG_SAMPLE_COUNT; i += INDEX_STEP) {
        uint32_t val1 = pcg32_next_u32(&rng1);
        uint32_t val2 = pcg32_next_u32(&rng2);
        TEST_CHECK_TRUE(ctx, val1 == val2);
    }

    for (size_t i = INDEX_FIRST; i < TEST_PCG_SAMPLE_COUNT; i += INDEX_STEP) {
        uint32_t bounded = pcg32_next_u32_bounded(&rng1, TEST_PCG_BOUND_100);
        TEST_CHECK_TRUE(ctx, bounded < TEST_PCG_BOUND_100);
    }

    TEST_CHECK_TRUE(ctx, pcg32_next_u32(NULL) == U32_ZERO);
    TEST_CHECK_TRUE(ctx, pcg32_next_u32_bounded(NULL, TEST_PCG_BOUND_100) == U32_ZERO);
    TEST_CHECK_TRUE(ctx, pcg32_next_u32_bounded(&rng1, U32_ZERO) == U32_ZERO);
}

static void test_float_distribution_and_ranges(TestCaseContext *ctx)
{
    Pcg32 rng = pcg32_default();

    for (size_t i = INDEX_FIRST; i < TEST_PCG_SAMPLE_COUNT; i += INDEX_STEP) {
        float f = pcg32_next_f32(&rng);
        TEST_CHECK_TRUE(ctx, f >= MATH_ZERO_F32 && f < MATH_ONE_F32);

        float rf = pcg32_next_f32_range(&rng, TEST_PCG_FLOAT_MIN, TEST_PCG_FLOAT_MAX);
        TEST_CHECK_TRUE(ctx, rf >= TEST_PCG_FLOAT_MIN && rf <= TEST_PCG_FLOAT_MAX);
    }
}

static const TestCaseDesc k_random_pcg_cases[] = {
    {TEST_CASE_RANDOM_PCG_DETERMINISM, test_determinism_and_bounds},
    {TEST_CASE_RANDOM_PCG_FLOAT_RANGE, test_float_distribution_and_ranges}};

void test_random_pcg_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RANDOM_PCG_SUITE_NAME;
    suite.cases = k_random_pcg_cases;
    suite.case_count = sizeof(k_random_pcg_cases) / sizeof(k_random_pcg_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
