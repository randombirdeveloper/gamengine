#include "game/test_fps_build_wall.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_build_wall.h"
#include "game/test_fps_build_wall_defs.h"

static void test_lifecycle(TestCaseContext *ctx)
{
    FpsBuildWallManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_build_wall_manager_init(&mgr));
    TEST_CHECK_U32_EQ(ctx, mgr.active_count, U32_ZERO);

    uint32_t wall_idx = 0U;
    TEST_CHECK_OK(ctx, fps_build_wall_spawn(&mgr, vec3_create(5.0f, 0.0f, 5.0f), 0.0f, &wall_idx));
    TEST_CHECK_U32_EQ(ctx, mgr.active_count, U32_ONE);
    TEST_CHECK_TRUE(ctx, mgr.walls[wall_idx].is_active);
    TEST_CHECK_U32_EQ(ctx, mgr.walls[wall_idx].health, FPS_BUILD_WALL_MAX_HEALTH);
    TEST_CHECK_U32_EQ(ctx, mgr.walls[wall_idx].crack_stage, FPS_BUILD_WALL_STAGE_0);
    TEST_CHECK_U32_EQ(ctx, fps_build_wall_get_color(&mgr.walls[wall_idx]), FPS_BUILD_WALL_COLOR_INTACT);

    bool destroyed = false;
    TEST_CHECK_OK(ctx, fps_build_wall_apply_damage(&mgr, wall_idx, 250U, &destroyed));
    TEST_CHECK_FALSE(ctx, destroyed);
    TEST_CHECK_U32_EQ(ctx, mgr.walls[wall_idx].crack_stage, FPS_BUILD_WALL_STAGE_1);
    TEST_CHECK_U32_EQ(ctx, fps_build_wall_get_color(&mgr.walls[wall_idx]), FPS_BUILD_WALL_COLOR_DAMAGED);

    TEST_CHECK_OK(ctx, fps_build_wall_apply_damage(&mgr, wall_idx, 150U, &destroyed));
    TEST_CHECK_FALSE(ctx, destroyed);
    TEST_CHECK_U32_EQ(ctx, mgr.walls[wall_idx].crack_stage, FPS_BUILD_WALL_STAGE_2);
    TEST_CHECK_U32_EQ(ctx, fps_build_wall_get_color(&mgr.walls[wall_idx]), FPS_BUILD_WALL_COLOR_CRITICAL);

    TEST_CHECK_OK(ctx, fps_build_wall_apply_damage(&mgr, wall_idx, 200U, &destroyed));
    TEST_CHECK_TRUE(ctx, destroyed);
    TEST_CHECK_FALSE(ctx, mgr.walls[wall_idx].is_active);
    TEST_CHECK_U32_EQ(ctx, mgr.active_count, U32_ZERO);

    TEST_CHECK_OK(ctx, fps_build_wall_spawn(&mgr, vec3_create(10.0f, 0.0f, 10.0f), 0.0f, &wall_idx));
    uint32_t count = 0U;
    TEST_CHECK_OK(ctx, fps_build_wall_damage_in_radius(&mgr, vec3_create(10.0f, FPS_BUILD_WALL_SPAWN_OFFSET_Y, 10.0f), 5.0f, 600U, &count));
    TEST_CHECK_U32_EQ(ctx, count, U32_ONE);

    TEST_CHECK_RESULT(ctx, fps_build_wall_manager_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_build_wall_spawn(NULL, vec3_zero(), 0.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_build_wall_apply_damage(NULL, 0U, 10U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_build_wall_apply_damage(&mgr, FPS_BUILD_WALL_CAPACITY, 10U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_build_wall_damage_in_radius(NULL, vec3_zero(), 1.0f, 10U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_spatial(TestCaseContext *ctx)
{
    FpsBuildWallManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_build_wall_manager_init(&mgr));

    uint32_t wall_idx = 0U;
    TEST_CHECK_OK(ctx, fps_build_wall_spawn(&mgr, vec3_create(0.0f, 0.0f, 5.0f), 0.0f, &wall_idx));

    Ray3 hit_ray = ray3_create(vec3_create(0.0f, FPS_BUILD_WALL_SPAWN_OFFSET_Y, 0.0f), vec3_create(0.0f, 0.0f, 1.0f));
    float hit_dist = 0.0f;
    uint32_t out_idx = 0U;
    TEST_CHECK_OK(ctx, fps_build_wall_raycast(&mgr, hit_ray, 10.0f, &hit_dist, &out_idx));
    TEST_CHECK_TRUE(ctx, hit_dist > 4.0f && hit_dist < 5.0f);
    TEST_CHECK_U32_EQ(ctx, out_idx, wall_idx);

    Ray3 miss_ray = ray3_create(vec3_create(20.0f, 0.0f, 0.0f), vec3_create(0.0f, 1.0f, 0.0f));
    TEST_CHECK_RESULT(ctx, fps_build_wall_raycast(&mgr, miss_ray, 10.0f, &hit_dist, &out_idx), ENGINE_RESULT_ERR_NOT_FOUND);

    Vec3 inside = vec3_create(0.0f, FPS_BUILD_WALL_SPAWN_OFFSET_Y, 5.0f);
    Vec3 pushed = vec3_zero();
    TEST_CHECK_OK(ctx, fps_build_wall_resolve_collision(&mgr, inside, 0.5f, &pushed));
    TEST_CHECK_TRUE(ctx, fabsf(pushed.z - 5.0f) > 0.4f || fabsf(pushed.x) > 1.5f);

    TEST_CHECK_RESULT(ctx, fps_build_wall_raycast(NULL, hit_ray, 10.0f, &hit_dist, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_build_wall_resolve_collision(NULL, inside, 0.5f, &pushed), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_build_wall_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_BUILD_WALL_CASE_LIFECYCLE, test_lifecycle},
        {TEST_FPS_BUILD_WALL_CASE_SPATIAL, test_spatial}
    };
    TestSuiteDesc suite = {TEST_FPS_BUILD_WALL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
