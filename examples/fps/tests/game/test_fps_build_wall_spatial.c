#include "game/test_fps_build_wall_spatial.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_build_wall_spatial.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_build_wall_spatial_defs.h"

static void test_behavior(TestCaseContext *context)
{
    FpsBuildWallManager walls = {0};
    TEST_CHECK_OK(context, fps_build_wall_manager_init(&walls));
    TEST_CHECK_OK(context, fps_build_wall_spawn(&walls, vec3_zero(), FPS_F32_ZERO, NULL));
    Vec3 point = walls.walls[U32_ZERO].position;
    Vec3 resolved = vec3_zero();
    TEST_CHECK_OK(context, fps_build_wall_resolve_collision(&walls, point, FPS_F32_HALF, &resolved));
    TEST_CHECK_TRUE(context, vec3_distance(point, resolved) > FPS_F32_HALF);
    Ray3 ray = ray3_create(vec3_add(point, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -TEST_TACTICAL_DISTANCE)),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    float distance = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_build_wall_raycast(&walls, ray, TEST_TACTICAL_DISTANCE, &distance, NULL));
    TEST_CHECK_TRUE(context, distance < TEST_TACTICAL_DISTANCE);
    TEST_CHECK_RESULT(context, fps_build_wall_raycast(&walls, ray, FPS_F32_ZERO, &distance, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_build_wall_spatial_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_TACTICAL_SPATIAL_CASE, test_behavior}};
    const TestSuiteDesc suite = {TEST_FPS_BUILD_WALL_SPATIAL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
