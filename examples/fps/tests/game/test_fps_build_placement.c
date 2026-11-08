#include "game/test_fps_build_placement.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_build_placement.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_build_placement_defs.h"

static void test_behavior(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->build_walls.placement_distance = TEST_TACTICAL_DISTANCE;
    game->player.position = game->hospital.rooms[U32_ZERO].center;
    game->player.position.y = FPS_F32_ZERO;
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] = TEST_TACTICAL_TWO;
    FpsBuildPlacementRequest request = {&game->hospital, &game->build_walls, &game->player, TEST_TACTICAL_DISTANCE};
    Vec3 preview = vec3_zero();
    bool valid = false;
    TEST_CHECK_OK(context, fps_build_placement_query(&request, &preview, &valid));
    TEST_CHECK_TRUE(context, valid);
    bool placed = false;
    TEST_CHECK_OK(context, fps_build_placement_try(game, &placed));
    TEST_CHECK_TRUE(context, placed);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(preview, game->build_walls.walls[U32_ZERO].position), FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    TEST_CHECK_U32_EQ(context, game->throwables.inventory[FPS_THROWABLE_KIND_ROCK], U32_ONE);
    TEST_CHECK_OK(context, fps_build_placement_try(game, &placed));
    TEST_CHECK_TRUE(context, placed);
    TEST_CHECK_U32_EQ(context, game->throwables.inventory[FPS_THROWABLE_KIND_ROCK], U32_ZERO);
    TEST_CHECK_OK(context, fps_build_placement_try(game, &placed));
    TEST_CHECK_FALSE(context, placed);
    game->build_walls.active_count = FPS_BUILD_WALL_CAPACITY;
    TEST_CHECK_OK(context, fps_build_placement_query(&request, &preview, &valid));
    TEST_CHECK_FALSE(context, valid);
    TEST_CHECK_RESULT(context, fps_build_placement_query(NULL, &preview, &valid), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    request.distance = NAN;
    TEST_CHECK_RESULT(context, fps_build_placement_query(&request, &preview, &valid), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_build_placement_try(NULL, &placed), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_build_placement_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_TACTICAL_PLACEMENT_CASE, test_behavior}};
    const TestSuiteDesc suite = {TEST_FPS_BUILD_PLACEMENT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
