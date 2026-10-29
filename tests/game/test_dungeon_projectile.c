#include "game/test_dungeon_projectile.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_matrix.h"
#include "game/dungeon_projectile.h"
#include "game/test_dungeon_projectile_defs.h"

static void test_projectile_lifecycle_and_movement(TestCaseContext *ctx)
{
    DungeonProjectilePool pool;
    TEST_CHECK_OK(ctx, dungeon_projectile_init(&pool));
    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(&pool), 0U);

    TEST_CHECK_OK(ctx, dungeon_projectile_spawn(
        &pool,
        TEST_PROJ_SPAWN_X,
        TEST_PROJ_SPAWN_Y,
        TEST_PROJ_DIR_X,
        TEST_PROJ_DIR_Y,
        DUNGEON_PROJECTILE_SPEED_ARROW,
        TEST_PROJ_DAMAGE,
        DUNGEON_PROJECTILE_OWNER_PLAYER,
        DUNGEON_PROJECTILE_TYPE_ARROW));

    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(&pool), 1U);

    DungeonMatrix matrix;
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_FLOOR));

    float initial_x = pool.projectiles[0].x;
    TEST_CHECK_OK(ctx, dungeon_projectile_update(&pool, &matrix, TEST_PROJ_STEP_SEC));
    TEST_CHECK_TRUE(ctx, pool.projectiles[0].x > initial_x);

    TEST_CHECK_OK(ctx, dungeon_projectile_update(&pool, &matrix, TEST_PROJ_EXPIRE_SEC));
    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(&pool), 0U);
}

static void test_projectile_hit_detection(TestCaseContext *ctx)
{
    DungeonProjectilePool pool;
    TEST_CHECK_OK(ctx, dungeon_projectile_init(&pool));

    TEST_CHECK_OK(ctx, dungeon_projectile_spawn(
        &pool,
        TEST_PROJ_SPAWN_X,
        TEST_PROJ_SPAWN_Y,
        TEST_PROJ_DIR_X,
        TEST_PROJ_DIR_Y,
        DUNGEON_PROJECTILE_SPEED_ARROW,
        TEST_PROJ_DAMAGE,
        DUNGEON_PROJECTILE_OWNER_PLAYER,
        DUNGEON_PROJECTILE_TYPE_ARROW));

    float damage_dealt = 0.0f;
    TEST_CHECK_OK(ctx, dungeon_projectile_check_hit(
        &pool,
        TEST_PROJ_SPAWN_X + 2.0f,
        TEST_PROJ_SPAWN_Y,
        10.0f,
        0U,
        &damage_dealt));

    TEST_CHECK_FLOAT_NEAR(ctx, damage_dealt, TEST_PROJ_DAMAGE, 0.001f);
    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(&pool), 0U);
}

static void test_projectile_invalid_args(TestCaseContext *ctx)
{
    float damage = 0.0f;
    uint32_t pixels[16] = {0};
    DungeonMatrix matrix;
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_FLOOR));

    TEST_CHECK_RESULT(ctx, dungeon_projectile_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_spawn(NULL, 0.0f, 0.0f, 1.0f, 0.0f, 10.0f, 5.0f, 0U, 0U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_update(NULL, &matrix, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_check_hit(NULL, 0.0f, 0.0f, 5.0f, 0U, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_render(NULL, pixels, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(NULL), 0U);

    DungeonProjectilePool pool;
    TEST_CHECK_OK(ctx, dungeon_projectile_init(&pool));
    TEST_CHECK_RESULT(ctx, dungeon_projectile_spawn(&pool, 0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 5.0f, 0U, 0U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_update(&pool, NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_update(&pool, &matrix, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_projectile_check_hit(&pool, 0.0f, 0.0f, 5.0f, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_projectile_cases[] = {
    {TEST_CASE_DUNGEON_PROJECTILE_LIFECYCLE, test_projectile_lifecycle_and_movement},
    {TEST_CASE_DUNGEON_PROJECTILE_HIT, test_projectile_hit_detection},
    {TEST_CASE_DUNGEON_PROJECTILE_INVALID, test_projectile_invalid_args}};

void test_dungeon_projectile_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_PROJECTILE_SUITE_NAME;
    suite.cases = k_dungeon_projectile_cases;
    suite.case_count = sizeof(k_dungeon_projectile_cases) / sizeof(k_dungeon_projectile_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
