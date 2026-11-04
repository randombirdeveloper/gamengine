#include "game/test_fps_impact_pool.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_impact_pool.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_impact_pool_defs.h"
#include "memory/failing_allocator.h"
#include "memory/tracking_allocator.h"

static void test_init_and_null_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsImpactPool pool = {0};
    TEST_CHECK_RESULT(ctx, fps_impact_pool_init(NULL, alloc, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_impact_pool_init(&pool, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsDecalConfig invalid_cfg = {0};
    TEST_CHECK_RESULT(ctx, fps_impact_pool_init(&pool, alloc, &invalid_cfg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.capacity, (uint64_t)FPS_DECAL_DEFAULT_CAPACITY);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, U64_ZERO);
    TEST_CHECK_OK(ctx, fps_impact_pool_reset(&pool));
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_add_decals_all_materials(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    FpsSurfaceMaterial materials[] = {FPS_MATERIAL_CONCRETE, FPS_MATERIAL_METAL, FPS_MATERIAL_WOOD, FPS_MATERIAL_FLESH};
    for (size_t i = SIZE_ZERO; i < sizeof(materials) / sizeof(materials[INDEX_FIRST]); i += SIZE_ONE) {
        FpsFeedbackEvent ev = {
            .kind = FPS_FEEDBACK_IMPACT, .shot_id = (uint64_t)(i + U32_ONE), .material = (uint32_t)materials[i],
            .position = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE),
            .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
        };
        TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    }
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)(sizeof(materials) / sizeof(materials[INDEX_FIRST])));
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[INDEX_FIRST].size, FPS_DECAL_SIZE_CONCRETE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[U32_ONE].size, FPS_DECAL_SIZE_METAL, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[U32_TWO].size, FPS_DECAL_SIZE_WOOD, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[INDEX_FIRST + sizeof(materials) / sizeof(materials[INDEX_FIRST]) - SIZE_ONE].size, FPS_DECAL_SIZE_FLESH, MATH_EPSILON_F32);
    float dot_t_n = vec3_dot(pool.entries[INDEX_FIRST].tangent, pool.entries[INDEX_FIRST].world_normal);
    TEST_CHECK_FLOAT_NEAR(ctx, dot_t_n, FPS_F32_ZERO, MATH_EPSILON_F32);
    float dot_b_n = vec3_dot(pool.entries[INDEX_FIRST].bitangent, pool.entries[INDEX_FIRST].world_normal);
    TEST_CHECK_FLOAT_NEAR(ctx, dot_b_n, FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_deterministic_recycling(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsDecalConfig cfg = {
        TEST_FPS_IMPACT_POOL_CAPACITY, TEST_FPS_IMPACT_POOL_LIFETIME, TEST_FPS_IMPACT_POOL_FADE, TEST_FPS_IMPACT_POOL_OFFSET,
        TEST_FPS_IMPACT_POOL_SIZE_CONCRETE, TEST_FPS_IMPACT_POOL_SIZE_METAL, TEST_FPS_IMPACT_POOL_SIZE_WOOD, TEST_FPS_IMPACT_POOL_SIZE_FLESH
    };
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, &cfg));
    for (size_t i = SIZE_ZERO; i < (size_t)TEST_FPS_IMPACT_POOL_CAPACITY; i += SIZE_ONE) {
        FpsFeedbackEvent ev = {
            .kind = FPS_FEEDBACK_IMPACT, .shot_id = (uint64_t)(i + U32_ONE),
            .position = vec3_create((float)i, FPS_F32_ZERO, FPS_F32_ZERO),
            .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)
        };
        TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    }
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)TEST_FPS_IMPACT_POOL_CAPACITY);
    TEST_CHECK_U64_EQ(ctx, pool.entries[INDEX_FIRST].shot_id, (uint64_t)U32_ONE);
    FpsFeedbackEvent overflow_ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = (uint64_t)(TEST_FPS_IMPACT_POOL_CAPACITY + U32_ONE),
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &overflow_ev, NULL));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)TEST_FPS_IMPACT_POOL_CAPACITY);
    TEST_CHECK_U64_EQ(ctx, pool.entries[INDEX_FIRST].shot_id, (uint64_t)(TEST_FPS_IMPACT_POOL_CAPACITY + U32_ONE));
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_lifetime_and_fade(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsDecalConfig cfg = {
        TEST_FPS_IMPACT_POOL_CAPACITY, TEST_FPS_IMPACT_POOL_LIFETIME, TEST_FPS_IMPACT_POOL_FADE, TEST_FPS_IMPACT_POOL_OFFSET,
        TEST_FPS_IMPACT_POOL_SIZE_CONCRETE, TEST_FPS_IMPACT_POOL_SIZE_METAL, TEST_FPS_IMPACT_POOL_SIZE_WOOD, TEST_FPS_IMPACT_POOL_SIZE_FLESH
    };
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, &cfg));
    FpsFeedbackEvent ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE,
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    TEST_CHECK_OK(ctx, fps_impact_pool_update(&pool, TEST_FPS_IMPACT_POOL_HALF_LIFETIME, NULL));
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[INDEX_FIRST].alpha, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_OK(ctx, fps_impact_pool_update(&pool, TEST_FPS_IMPACT_POOL_FADE_START - TEST_FPS_IMPACT_POOL_HALF_LIFETIME, NULL));
    TEST_CHECK_FLOAT_NEAR(ctx, pool.entries[INDEX_FIRST].alpha, TEST_FPS_IMPACT_POOL_EXPECTED_ALPHA, MATH_EPSILON_F32);
    TEST_CHECK_OK(ctx, fps_impact_pool_update(&pool, TEST_FPS_IMPACT_POOL_HUGE_DELTA, NULL));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, U64_ZERO);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_purge_receiver(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    FpsObjectRef ref_a = {TEST_FPS_IMPACT_REF_KIND_A, TEST_FPS_IMPACT_REF_IDX_A, TEST_FPS_IMPACT_REF_GEN_A, U32_ZERO};
    FpsObjectRef ref_b = {TEST_FPS_IMPACT_REF_KIND_B, TEST_FPS_IMPACT_REF_IDX_B, TEST_FPS_IMPACT_REF_GEN_B, U32_ZERO};
    FpsFeedbackEvent ev_a = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .target = ref_a,
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)
    };
    FpsFeedbackEvent ev_b = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_TWO, .target = ref_b,
        .position = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev_a, NULL));
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev_b, NULL));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)U32_TWO);
    TEST_CHECK_OK(ctx, fps_impact_pool_purge_receiver(&pool, ref_a));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)U32_ONE);
    TEST_CHECK_FALSE(ctx, pool.entries[INDEX_FIRST].is_active);
    TEST_CHECK_TRUE(ctx, pool.entries[U32_ONE].is_active);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_oom_sweep(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FailingAllocator failer = {0};
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, alloc, U64_ONE, false, &fail_alloc));
    FpsImpactPool pool = {0};
    TEST_CHECK_RESULT(ctx, fps_impact_pool_init(&pool, fail_alloc, NULL), ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_extract(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    FpsFeedbackEvent ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .material = FPS_MATERIAL_CONCRETE,
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    DecalPassInstance instances[U32_TWO];
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, fps_impact_pool_extract_instances(&pool, instances, U32_TWO, &count));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)count, (uint64_t)U32_ONE);
    TEST_CHECK_FLOAT_NEAR(ctx, instances[INDEX_FIRST].world_position.x, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, instances[INDEX_FIRST].local_hit.x, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)instances[INDEX_FIRST].material_slot, (uint64_t)FPS_MATERIAL_CONCRETE);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

void test_fps_impact_pool_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_IMPACT_CASE_INIT, test_init_and_null_guards},
        {TEST_FPS_IMPACT_CASE_MATERIALS, test_add_decals_all_materials},
        {TEST_FPS_IMPACT_CASE_RECYCLING, test_deterministic_recycling},
        {TEST_FPS_IMPACT_CASE_LIFETIME, test_lifetime_and_fade},
        {TEST_FPS_IMPACT_CASE_PURGE, test_purge_receiver},
        {TEST_FPS_IMPACT_CASE_EXTRACT, test_extract},
        {TEST_FPS_IMPACT_CASE_OOM, test_oom_sweep}
    };
    TestSuiteDesc suite = {TEST_FPS_IMPACT_POOL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
