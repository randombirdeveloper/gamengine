#include "renderer/core/test_material_cache.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/core/material_cache.h"
#include "renderer/core/test_material_cache_defs.h"

static void test_material_cache_deduplication(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MaterialCache cache;
    TEST_CHECK_OK(ctx, material_cache_init(&cache, tracked, TEST_MAT_INIT_CAP));

    MaterialStateDesc desc_a = {0};
    desc_a.pipeline.slot_index = TEST_MAT_PIPELINE_A;
    desc_a.pipeline.generation = TEST_MAT_GEN_A;
    desc_a.texture.slot_index = TEST_MAT_TEXTURE_A;
    desc_a.texture.generation = TEST_MAT_GEN_A;
    desc_a.sampler.slot_index = TEST_MAT_SAMPLER_A;
    desc_a.sampler.generation = TEST_MAT_GEN_A;
    desc_a.flags = TEST_MAT_FLAGS_A;

    MaterialStateDesc desc_b = {0};
    desc_b.pipeline.slot_index = TEST_MAT_PIPELINE_B;
    desc_b.pipeline.generation = TEST_MAT_GEN_B;
    desc_b.texture.slot_index = TEST_MAT_TEXTURE_B;
    desc_b.texture.generation = TEST_MAT_GEN_B;
    desc_b.sampler.slot_index = TEST_MAT_SAMPLER_B;
    desc_b.sampler.generation = TEST_MAT_GEN_B;
    desc_b.flags = TEST_MAT_FLAGS_B;

    uint32_t id_a1 = RENDER_MATERIAL_INVALID_ID;
    TEST_CHECK_OK(ctx, material_cache_get_or_create(&cache, &desc_a, &id_a1));
    TEST_CHECK_U32_EQ(ctx, id_a1, RENDER_MATERIAL_INDEX_ZERO);

    uint32_t id_b = RENDER_MATERIAL_INVALID_ID;
    TEST_CHECK_OK(ctx, material_cache_get_or_create(&cache, &desc_b, &id_b));
    TEST_CHECK_TRUE(ctx, id_b != id_a1);

    uint32_t id_a2 = RENDER_MATERIAL_INVALID_ID;
    TEST_CHECK_OK(ctx, material_cache_get_or_create(&cache, &desc_a, &id_a2));
    TEST_CHECK_U32_EQ(ctx, id_a2, id_a1);
    TEST_CHECK_U32_EQ(ctx, material_cache_count(&cache), TEST_MAT_INIT_CAP);

    MaterialStateDesc retrieved_a = {0};
    TEST_CHECK_OK(ctx, material_cache_get(&cache, id_a1, &retrieved_a));
    TEST_CHECK_U32_EQ(ctx, retrieved_a.pipeline.slot_index, TEST_MAT_PIPELINE_A);
    TEST_CHECK_U32_EQ(ctx, retrieved_a.flags, TEST_MAT_FLAGS_A);

    TEST_CHECK_OK(ctx, material_cache_cleanup(&cache));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_material_cache_growth_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MaterialCache cache;
    TEST_CHECK_OK(ctx, material_cache_init(&cache, tracked, TEST_MAT_INIT_CAP));

    for (uint32_t i = RENDER_MATERIAL_INDEX_ZERO; i < TEST_MAT_OVERFLOW_COUNT; ++i) {
        MaterialStateDesc desc = {0};
        desc.pipeline.slot_index = i + RENDER_INT_ONE;
        desc.pipeline.generation = RENDER_INT_ONE;
        uint32_t id = RENDER_MATERIAL_INVALID_ID;
        TEST_CHECK_OK(ctx, material_cache_get_or_create(&cache, &desc, &id));
        TEST_CHECK_U32_EQ(ctx, id, i);
    }
    TEST_CHECK_U32_EQ(ctx, material_cache_count(&cache), TEST_MAT_OVERFLOW_COUNT);

    MaterialStateDesc dummy;
    TEST_CHECK_RESULT(ctx, material_cache_get(&cache, TEST_MAT_INVALID_ID, &dummy), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, material_cache_init(NULL, tracked, TEST_MAT_INIT_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, material_cache_get_or_create(NULL, &dummy, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, material_cache_get(NULL, RENDER_MATERIAL_INDEX_ZERO, &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, material_cache_cleanup(&cache));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc MATERIAL_CACHE_CASES[] = {
    { TEST_MATERIAL_CACHE_CASE_DEDUP, test_material_cache_deduplication },
    { TEST_MATERIAL_CACHE_CASE_GROWTH, test_material_cache_growth_and_guards }
};

void test_material_cache_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MATERIAL_CACHE_SUITE_NAME;
    suite.cases = MATERIAL_CACHE_CASES;
    suite.case_count = sizeof(MATERIAL_CACHE_CASES) / sizeof(MATERIAL_CACHE_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
