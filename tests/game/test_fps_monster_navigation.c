#include "game/test_fps_monster_navigation.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_monster_navigation.h"
#include "game/test_fps_monster_navigation_defs.h"
#include "math/math_defs.h"

static void test_init_and_invalidate(TestCaseContext *ctx)
{
    FpsMonsterNavPath nav = {0};
    TEST_CHECK_OK(ctx, fps_monster_nav_init(&nav));
    TEST_CHECK_FALSE(ctx, nav.has_path);
    TEST_CHECK_U32_EQ(ctx, nav.waypoint_count, U32_ZERO);

    nav.has_path = true;
    nav.waypoint_count = U32_ONE;
    TEST_CHECK_OK(ctx, fps_monster_nav_invalidate(&nav));
    TEST_CHECK_FALSE(ctx, nav.has_path);
    TEST_CHECK_U32_EQ(ctx, nav.waypoint_count, U32_ZERO);
}

static void test_direct_path_unblocked(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsMonsterNavPath nav = {0};
    TEST_CHECK_OK(ctx, fps_monster_nav_init(&nav));

    Vec3 from = hospital.rooms[U32_ZERO].center;
    Vec3 to = from;
    to.x += MATH_ONE_F32;

    TEST_CHECK_OK(ctx, fps_monster_nav_update_path(&nav, &hospital, from, to, TEST_MONSTER_NAV_REV_ONE));
    TEST_CHECK_TRUE(ctx, nav.has_path);
    TEST_CHECK_U32_EQ(ctx, nav.waypoint_count, U32_ONE);

    Vec3 move_dir = vec3_zero();
    bool arrived = false;
    TEST_CHECK_OK(ctx, fps_monster_nav_get_direction(&nav, from, TEST_MONSTER_NAV_DT, &move_dir, &arrived));
    TEST_CHECK_FALSE(ctx, arrived);
    TEST_CHECK_FLOAT_NEAR(ctx, move_dir.x, MATH_ONE_F32, MATH_EPSILON_F32);
}

static void test_door_waypoint_when_blocked(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsMonsterNavPath nav = {0};
    TEST_CHECK_OK(ctx, fps_monster_nav_init(&nav));

    Vec3 from = hospital.rooms[U32_ZERO].center;
    Vec3 to = hospital.rooms[U32_ONE].center;

    TEST_CHECK_OK(ctx, fps_monster_nav_update_path(&nav, &hospital, from, to, TEST_MONSTER_NAV_REV_ONE));
    TEST_CHECK_FALSE(ctx, nav.has_path);
    TEST_CHECK_U32_EQ(ctx, nav.waypoint_count, U32_ZERO);

    Vec3 move_dir = vec3_zero();
    bool arrived = false;
    TEST_CHECK_OK(ctx, fps_monster_nav_get_direction(&nav, from, TEST_MONSTER_NAV_DT, &move_dir, &arrived));
    TEST_CHECK_TRUE(ctx, arrived);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(move_dir), MATH_ZERO_F32, MATH_EPSILON_F32);
}

static void test_arrival_and_stuck_avoidance(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsMonsterNavPath nav = {0};
    TEST_CHECK_OK(ctx, fps_monster_nav_init(&nav));

    Vec3 from = hospital.rooms[U32_ZERO].center;
    Vec3 to = from;
    to.x += MATH_HALF_F32;

    TEST_CHECK_OK(ctx, fps_monster_nav_update_path(&nav, &hospital, from, to, TEST_MONSTER_NAV_REV_ONE));

    Vec3 move_dir = vec3_zero();
    bool arrived = false;
    TEST_CHECK_OK(ctx, fps_monster_nav_get_direction(&nav, to, TEST_MONSTER_NAV_DT, &move_dir, &arrived));
    TEST_CHECK_TRUE(ctx, arrived);

    Vec3 far_to = from;
    far_to.x += MATH_TWO_F32 + MATH_TWO_F32;
    TEST_CHECK_OK(ctx, fps_monster_nav_update_path(&nav, &hospital, from, far_to, TEST_MONSTER_NAV_REV_ONE + U32_ONE));
    TEST_CHECK_OK(ctx, fps_monster_nav_get_direction(&nav, from, TEST_MONSTER_NAV_DT_LONG, &move_dir, &arrived));
    TEST_CHECK_FALSE(ctx, arrived);
}

static void test_invalid_argument_guards(TestCaseContext *ctx)
{
    FpsMonsterNavPath nav = {0};
    FpsHospital hospital = {0};
    Vec3 pos = vec3_zero();
    Vec3 dir = vec3_zero();
    bool arrived = false;

    TEST_CHECK_RESULT(ctx, fps_monster_nav_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_invalidate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_update_path(NULL, &hospital, pos, pos, TEST_MONSTER_NAV_REV_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_update_path(&nav, NULL, pos, pos, TEST_MONSTER_NAV_REV_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_get_direction(NULL, pos, TEST_MONSTER_NAV_DT, &dir, &arrived), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_get_direction(&nav, pos, TEST_MONSTER_NAV_DT_INVALID, &dir, &arrived), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_get_direction(&nav, pos, TEST_MONSTER_NAV_DT, NULL, &arrived), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_nav_get_direction(&nav, pos, TEST_MONSTER_NAV_DT, &dir, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_monster_navigation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MONSTER_NAV_CASE_INIT, test_init_and_invalidate},
        {TEST_MONSTER_NAV_CASE_DIRECT, test_direct_path_unblocked},
        {TEST_MONSTER_NAV_CASE_DOORWAY, test_door_waypoint_when_blocked},
        {TEST_MONSTER_NAV_CASE_AVOIDANCE, test_arrival_and_stuck_avoidance},
        {TEST_MONSTER_NAV_CASE_GUARDS, test_invalid_argument_guards}
    };
    TestSuiteDesc suite = {TEST_MONSTER_NAV_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
