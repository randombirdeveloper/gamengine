#include "game/test_fps_magazine_props.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_hospital.h"
#include "game/fps_magazine_props.h"
#include "game/test_fps_magazine_props_defs.h"
#include "math/math_defs.h"

static void test_mag_lifecycle(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    TEST_CHECK_OK(ctx, fps_magazine_pool_init(&pool));
    TEST_CHECK_U32_EQ(ctx, pool.count, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, pool.next_index, U32_ZERO);

    Vec3 spawn_pos = vec3_create(MATH_ZERO_F32, TEST_MAG_SPAWN_HEIGHT, MATH_ZERO_F32);
    Vec3 vel = vec3_zero();
    TEST_CHECK_OK(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_AK47, spawn_pos, vel));

    TEST_CHECK_U32_EQ(ctx, pool.count, U32_ONE);
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].is_active);
    TEST_CHECK_U32_EQ(ctx, pool.magazines[INDEX_FIRST].weapon_type, FPS_WEAPON_AK47);

    TEST_CHECK_OK(ctx, fps_magazine_pool_clear(&pool));
    TEST_CHECK_U32_EQ(ctx, pool.count, U32_ZERO);
    TEST_CHECK_FALSE(ctx, pool.magazines[INDEX_FIRST].is_active);
}

static void test_mag_physics(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    TEST_CHECK_OK(ctx, fps_magazine_pool_init(&pool));

    Vec3 spawn_pos = vec3_create(MATH_ZERO_F32, TEST_MAG_SPAWN_HEIGHT, MATH_ZERO_F32);
    Vec3 vel = vec3_create(MATH_ZERO_F32, TEST_MAG_INITIAL_VEL, MATH_ZERO_F32);
    TEST_CHECK_OK(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_GLOCK, spawn_pos, vel));

    TEST_CHECK_OK(ctx, fps_magazine_pool_update(&pool, TEST_MAG_PROPS_DT, NULL));
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].position.y < TEST_MAG_SPAWN_HEIGHT);

    TEST_CHECK_OK(ctx, fps_magazine_pool_update(&pool, TEST_MAG_EXPIRE_TIME, NULL));
    TEST_CHECK_FALSE(ctx, pool.magazines[INDEX_FIRST].is_active);
}

static void test_mag_hospital_collision(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    TEST_CHECK_OK(ctx, fps_magazine_pool_init(&pool));

    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    Vec3 spawn_pos = vec3_create(MATH_ZERO_F32, TEST_MAG_SPAWN_HEIGHT, MATH_ZERO_F32);
    Vec3 vel = vec3_create(MATH_ZERO_F32, TEST_MAG_INITIAL_VEL, MATH_ZERO_F32);
    TEST_CHECK_OK(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_AK47, spawn_pos, vel));

    for (uint32_t step = U32_ZERO; step < TEST_MAG_COLLISION_STEPS; step += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_magazine_pool_update(&pool, TEST_MAG_PROPS_DT, &hospital));
    }
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].is_active);
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].position.y >= MATH_ZERO_F32);
}

static void test_mag_pool_wrap(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    TEST_CHECK_OK(ctx, fps_magazine_pool_init(&pool));

    Vec3 spawn_pos = vec3_create(MATH_ZERO_F32, TEST_MAG_SPAWN_HEIGHT, MATH_ZERO_F32);
    Vec3 vel = vec3_zero();

    for (uint32_t i = U32_ZERO; i < (FPS_MAGAZINE_POOL_CAPACITY + U32_TWO); i += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_P90, spawn_pos, vel));
    }
    TEST_CHECK_U32_EQ(ctx, pool.count, FPS_MAGAZINE_POOL_CAPACITY);
    TEST_CHECK_U32_EQ(ctx, pool.next_index, U32_TWO);
}

static void test_invalid_guards(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    Vec3 pos = vec3_zero();
    Vec3 vel = vec3_zero();

    TEST_CHECK_RESULT(ctx, fps_magazine_pool_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_magazine_pool_spawn(NULL, FPS_WEAPON_AK47, pos, vel), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_COUNT, pos, vel), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_magazine_pool_update(NULL, TEST_MAG_PROPS_DT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_magazine_pool_update(&pool, TEST_MAG_PROPS_DT_INVALID, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_magazine_pool_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_mag_hospital_swept_wall_collision(TestCaseContext *ctx)
{
    FpsMagazinePool pool = {0};
    TEST_CHECK_OK(ctx, fps_magazine_pool_init(&pool));

    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    Vec3 spawn_pos = vec3_create(MATH_ZERO_F32, TEST_MAG_SPAWN_HEIGHT, TEST_MAG_ROOM0_Z);
    Vec3 vel = vec3_create(TEST_MAG_HORIZONTAL_SPEED, MATH_ZERO_F32, MATH_ZERO_F32);
    TEST_CHECK_OK(ctx, fps_magazine_pool_spawn(&pool, FPS_WEAPON_AK47, spawn_pos, vel));

    for (uint32_t step = U32_ZERO; step < TEST_MAG_COLLISION_STEPS; step += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_magazine_pool_update(&pool, TEST_MAG_PROPS_DT, &hospital));
    }
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].is_active);
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].position.x <= TEST_MAG_WALL_BOUND_X);
    TEST_CHECK_TRUE(ctx, pool.magazines[INDEX_FIRST].velocity.x <= MATH_ZERO_F32);
}

void test_fps_magazine_props_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MAG_PROPS_CASE_LIFECYCLE, test_mag_lifecycle},
        {TEST_MAG_PROPS_CASE_PHYSICS, test_mag_physics},
        {TEST_MAG_PROPS_CASE_HOSPITAL, test_mag_hospital_collision},
        {TEST_MAG_PROPS_CASE_SWEPT_WALL, test_mag_hospital_swept_wall_collision},
        {TEST_MAG_PROPS_CASE_WRAP, test_mag_pool_wrap},
        {TEST_MAG_PROPS_CASE_GUARDS, test_invalid_guards}
    };
    TestSuiteDesc suite = {TEST_MAG_PROPS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
