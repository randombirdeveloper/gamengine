#include "game/test_fps_build_fragments.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_build_fragments.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_build_fragments_defs.h"

static void test_behavior(TestCaseContext *context)
{
    FpsBuildWallManager walls = {0};
    TEST_CHECK_OK(context, fps_build_wall_manager_init(&walls));
    walls.fragment_seconds = TEST_TACTICAL_LIFETIME;
    walls.fragment_speed = TEST_TACTICAL_SPEED;
    walls.gravity = TEST_TACTICAL_GRAVITY;
    walls.crack_gap = TEST_TACTICAL_GAP;
    TEST_CHECK_OK(context, fps_build_wall_spawn(&walls, vec3_zero(), FPS_F32_ZERO, NULL));
    FpsBuildFragment before = {0};
    FpsBuildFragment after = {0};
    TEST_CHECK_OK(context, fps_build_fragments_query(&walls, U32_ZERO, U32_ZERO, &before));
    TEST_CHECK_TRUE(context, before.visible);
    TEST_CHECK_OK(context, fps_build_wall_apply_damage(&walls, U32_ZERO, TEST_TACTICAL_DAMAGE, NULL));
    TEST_CHECK_OK(context, fps_build_fragments_step(&walls, TEST_TACTICAL_STEP));
    TEST_CHECK_OK(context, fps_build_fragments_query(&walls, U32_ZERO, U32_ZERO, &after));
    TEST_CHECK_TRUE(context, vec3_distance(before.position, after.position) > FPS_F32_ZERO);
    TEST_CHECK_TRUE(context, after.scale.x < before.scale.x);
    TEST_CHECK_OK(context, fps_build_wall_apply_damage(&walls, U32_ZERO, FPS_BUILD_WALL_MAX_HEALTH, NULL));
    TEST_CHECK_FALSE(context, walls.walls[U32_ZERO].is_active);
    TEST_CHECK_OK(context, fps_build_fragments_query(&walls, U32_ZERO, U32_ONE, &after));
    TEST_CHECK_TRUE(context, after.visible);
    TEST_CHECK_OK(context, fps_build_fragments_step(&walls, TEST_TACTICAL_LIFETIME));
    TEST_CHECK_OK(context, fps_build_fragments_query(&walls, U32_ZERO, U32_ONE, &after));
    TEST_CHECK_FALSE(context, after.visible);
    TEST_CHECK_RESULT(context, fps_build_fragments_step(NULL, TEST_TACTICAL_STEP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_build_fragments_step(&walls, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_build_fragments_query(&walls, FPS_BUILD_WALL_CAPACITY, U32_ZERO, &after), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_build_fragments_query(&walls, U32_ZERO, FPS_BUILD_FRAGMENT_COUNT, &after), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_build_fragments_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_TACTICAL_FRAGMENTS_CASE, test_behavior}};
    const TestSuiteDesc suite = {TEST_FPS_BUILD_FRAGMENTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
