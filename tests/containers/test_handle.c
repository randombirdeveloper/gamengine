#include "containers/test_handle.h"
#include "containers/handle.h"
#include "containers/handle_defs.h"
#include "containers/test_handle_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_validity_and_equality(TestCaseContext *ctx)
{
    ResourceHandle invalid_h = resource_handle_make_invalid(TEST_HANDLE_TYPE_TEXTURE);
    ResourceHandle valid_h = resource_handle_make(
        TEST_HANDLE_SLOT_SAMPLE,
        TEST_HANDLE_GEN_SAMPLE,
        TEST_HANDLE_TYPE_TEXTURE);
    ResourceHandle same_h = resource_handle_make(
        TEST_HANDLE_SLOT_SAMPLE,
        TEST_HANDLE_GEN_SAMPLE,
        TEST_HANDLE_TYPE_TEXTURE);
    ResourceHandle other_type_h = resource_handle_make(
        TEST_HANDLE_SLOT_SAMPLE,
        TEST_HANDLE_GEN_SAMPLE,
        TEST_HANDLE_TYPE_BUFFER);

    TEST_CHECK_FALSE(ctx, resource_handle_is_valid(invalid_h, TEST_HANDLE_TYPE_TEXTURE));
    TEST_CHECK_TRUE(ctx, resource_handle_is_valid(valid_h, TEST_HANDLE_TYPE_TEXTURE));
    TEST_CHECK_FALSE(ctx, resource_handle_is_valid(valid_h, TEST_HANDLE_TYPE_BUFFER));
    TEST_CHECK_FALSE(ctx, resource_handle_is_valid(valid_h, HANDLE_TYPE_NONE));

    TEST_CHECK_TRUE(ctx, resource_handle_equals(valid_h, same_h));
    TEST_CHECK_FALSE(ctx, resource_handle_equals(valid_h, invalid_h));
    TEST_CHECK_FALSE(ctx, resource_handle_equals(valid_h, other_type_h));
}

static void test_wrap_around_and_packing(TestCaseContext *ctx)
{
    ResourceHandle original = resource_handle_make(
        TEST_HANDLE_SLOT_SAMPLE,
        UINT16_MAX,
        TEST_HANDLE_TYPE_TEXTURE);
    uint64_t packed = resource_handle_pack_u64(original);
    ResourceHandle unpacked = resource_handle_unpack_u64(packed);

    TEST_CHECK_U32_EQ(
        ctx,
        (uint32_t)resource_handle_next_generation(HANDLE_INVALID_GENERATION),
        (uint32_t)HANDLE_INITIAL_GENERATION);
    TEST_CHECK_U32_EQ(
        ctx,
        (uint32_t)resource_handle_next_generation(TEST_HANDLE_GEN_SAMPLE),
        (uint32_t)TEST_HANDLE_GEN_NEXT);
    TEST_CHECK_U32_EQ(
        ctx,
        (uint32_t)resource_handle_next_generation(UINT16_MAX),
        (uint32_t)HANDLE_INITIAL_GENERATION);

    TEST_CHECK_TRUE(ctx, resource_handle_equals(original, unpacked));
    TEST_CHECK_U32_EQ(ctx, unpacked.slot_index, TEST_HANDLE_SLOT_SAMPLE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)unpacked.generation, (uint32_t)UINT16_MAX);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)unpacked.resource_type_id, (uint32_t)TEST_HANDLE_TYPE_TEXTURE);
}

static const TestCaseDesc k_handle_cases[] = {
    {TEST_CASE_HANDLE_VALIDITY_AND_EQUALITY, test_validity_and_equality},
    {TEST_CASE_HANDLE_WRAP_AND_PACKING, test_wrap_around_and_packing}
};

void test_handle_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_HANDLE_SUITE_NAME;
    suite.cases = k_handle_cases;
    suite.case_count = sizeof(k_handle_cases) / sizeof(k_handle_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
