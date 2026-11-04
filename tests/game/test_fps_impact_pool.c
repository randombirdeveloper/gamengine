#include "game/test_fps_impact_pool.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_props.h"
#include "game/fps_impact_pool.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_impact_pool_defs.h"
#include "memory/failing_allocator.h"
#include "memory/tracking_allocator.h"

static void setup_minimal_hospital(FpsHospital *hospital)
{
    *hospital = (FpsHospital){0};
    for (uint32_t r = U32_ZERO; r < FPS_HOSPITAL_ROOM_COUNT; r += U32_ONE) {
        hospital->rooms[r].center = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, (float)r * TEST_FPS_IMPACT_ROOM_EXT_Z * FPS_DECAL_DOUBLE_FACTOR);
        hospital->rooms[r].extents = vec3_create(TEST_FPS_IMPACT_ROOM_EXT_X, TEST_FPS_IMPACT_ROOM_EXT_Y, TEST_FPS_IMPACT_ROOM_EXT_Z);
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) { hospital->doors[d].is_despawned = true; }
}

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
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(pool.entries[INDEX_FIRST].tangent, pool.entries[INDEX_FIRST].world_normal), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(pool.entries[INDEX_FIRST].bitangent, pool.entries[INDEX_FIRST].world_normal), FPS_F32_ZERO, MATH_EPSILON_F32);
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
    TEST_CHECK_U32_EQ(ctx, instances[INDEX_FIRST].vertex_count, DECAL_PASS_QUAD_VERTS);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_door_gap_and_rotating_leaf_polygon(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsHospital hospital = {0};
    setup_minimal_hospital(&hospital);
    hospital.doors[INDEX_FIRST].is_despawned = false;
    hospital.doors[INDEX_FIRST].generation = U32_ONE;
    hospital.doors[INDEX_FIRST].position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_IMPACT_ROOM_EXT_Z);
    hospital.doors[INDEX_FIRST].has_explicit_angle = true;
    hospital.doors[INDEX_FIRST].current_angle_deg = FPS_F32_ZERO;
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    FpsFeedbackEvent ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .material = FPS_MATERIAL_WOOD,
        .target = {(uint32_t)FPS_SURFACE_DOOR, U32_ZERO, U32_ONE, U32_ZERO},
        .position = vec3_create(TEST_FPS_IMPACT_DOOR_HIT_X, TEST_FPS_IMPACT_DOOR_HIT_Y, TEST_FPS_IMPACT_DOOR_HIT_Z),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, &hospital));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)pool.active_count, (uint64_t)U32_ONE);
    DecalPassInstance inst = {0};
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, fps_impact_pool_extract_instances(&pool, &inst, U32_ONE, &count));
    TEST_CHECK_U32_EQ(ctx, inst.vertex_count, DECAL_PASS_QUAD_VERTS);
    for (uint32_t i = U32_ZERO; i < inst.vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, inst.world_vertices[i].x <= TEST_FPS_IMPACT_DOOR_MAX_X + MATH_EPSILON_F32);
    }
    hospital.doors[INDEX_FIRST].current_angle_deg = TEST_FPS_IMPACT_DOOR_HALF_OPEN_DEG;
    TEST_CHECK_OK(ctx, fps_impact_pool_update(&pool, TEST_FPS_IMPACT_SMALL_DT, &hospital));
    TEST_CHECK_OK(ctx, fps_impact_pool_extract_instances(&pool, &inst, U32_ONE, &count));
    TEST_CHECK_TRUE(ctx, fabsf(inst.world_normal.x) > TEST_FPS_IMPACT_ROT_NORM_MIN);
    TEST_CHECK_TRUE(ctx, fabsf(inst.world_normal.z) > TEST_FPS_IMPACT_ROT_NORM_MIN);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(inst.world_normal, inst.tangent), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(inst.world_normal, inst.bitangent), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_fridge_shelf_and_nonuniform_prop_clipping(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &alloc));
    FpsHospital hospital = {0};
    setup_minimal_hospital(&hospital);
    hospital.prop_instance_count = U32_TWO;
    TEST_CHECK_OK(ctx, fps_hospital_prop_init_fridge(
        &hospital.prop_instances[INDEX_FIRST], U32_ZERO, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO), FPS_F32_ZERO));
    FpsHospitalPropInstance *scaled = &hospital.prop_instances[U32_ONE];
    scaled->generation = U32_ONE;
    scaled->room_index = U32_ZERO;
    scaled->model_kind = FPS_HOSPITAL_PROP_VENDING;
    scaled->position = vec3_create(TEST_FPS_IMPACT_PROP_POS_X, FPS_F32_ZERO, FPS_F32_ZERO);
    scaled->scale = vec3_create(TEST_FPS_IMPACT_PROP_SCALE_X, TEST_FPS_IMPACT_PROP_SCALE_Y, TEST_FPS_IMPACT_PROP_SCALE_Z);
    scaled->dimensions = vec3_create(FPS_F32_ONE, TEST_FPS_IMPACT_PROP_DIM_Y, FPS_F32_ONE);
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, alloc, NULL));
    FpsFeedbackEvent fridge_ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .material = FPS_MATERIAL_METAL,
        .target = {(uint32_t)FPS_SURFACE_PROP, U32_ZERO, U32_ONE, U32_ONE},
        .position = vec3_create(FPS_F32_ZERO, TEST_FPS_IMPACT_FRIDGE_HIT_Y, TEST_FPS_IMPACT_FRIDGE_FRONT_Z),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &fridge_ev, &hospital));
    FpsFeedbackEvent scaled_ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_TWO, .material = FPS_MATERIAL_CONCRETE,
        .target = {(uint32_t)FPS_SURFACE_PROP, U32_ONE, U32_ONE, U32_ZERO},
        .position = vec3_create(TEST_FPS_IMPACT_PROP_POS_X, TEST_FPS_IMPACT_PROP_HIT_Y, TEST_FPS_IMPACT_PROP_HIT_Z),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &scaled_ev, &hospital));
    DecalPassInstance instances[U32_TWO] = {0};
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, fps_impact_pool_extract_instances(&pool, instances, U32_TWO, &count));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)count, (uint64_t)U32_TWO);
    for (uint32_t i = U32_ZERO; i < instances[INDEX_FIRST].vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, instances[INDEX_FIRST].world_vertices[i].y <= TEST_FPS_IMPACT_FRIDGE_SHELF_Y + MATH_EPSILON_F32);
    }
    float span_x = fabsf(instances[U32_ONE].world_vertices[U32_ONE].x - instances[U32_ONE].world_vertices[INDEX_FIRST].x);
    TEST_CHECK_FLOAT_NEAR(ctx, span_x, FPS_DECAL_SIZE_CONCRETE, MATH_EPSILON_F32);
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
        {TEST_FPS_IMPACT_CASE_OOM, test_oom_sweep},
        {TEST_FPS_IMPACT_CASE_DOOR_ROT, test_door_gap_and_rotating_leaf_polygon},
        {TEST_FPS_IMPACT_CASE_FRIDGE_SCALE, test_fridge_shelf_and_nonuniform_prop_clipping}
    };
    TestSuiteDesc suite = {TEST_FPS_IMPACT_POOL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
