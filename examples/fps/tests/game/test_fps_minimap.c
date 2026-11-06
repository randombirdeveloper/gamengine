#include "game/test_fps_minimap.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_minimap.h"
#include "game/test_fps_minimap_defs.h"

static void test_minimap_guards(TestCaseContext *ctx)
{
    Vec2 sp = {0};
    bool in_b = false;
    UiRect r = { TEST_FPS_MINIMAP_RECT_X, TEST_FPS_MINIMAP_RECT_Y, TEST_FPS_MINIMAP_RECT_DIM, TEST_FPS_MINIMAP_RECT_DIM };
    Vec3 p0 = vec3_zero();

    TEST_CHECK_RESULT(ctx, fps_minimap_project_point(p0, p0, TEST_FPS_MINIMAP_RANGE, r, NULL, &in_b), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_project_point(p0, p0, TEST_FPS_MINIMAP_RANGE, r, &sp, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_project_point(p0, p0, TEST_FPS_MINIMAP_F32_ZERO, r, &sp, &in_b), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    UiRect bad_r = { TEST_FPS_MINIMAP_RECT_X, TEST_FPS_MINIMAP_RECT_Y, TEST_FPS_MINIMAP_F32_ZERO, TEST_FPS_MINIMAP_RECT_DIM };
    TEST_CHECK_RESULT(ctx, fps_minimap_project_point(p0, p0, TEST_FPS_MINIMAP_RANGE, bad_r, &sp, &in_b), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsMinimapFrame frame = {0};
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_RESULT(ctx, fps_minimap_build_frame(NULL, r, &frame), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_build_frame(&snapshot, r, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_build_frame(&snapshot, bad_r, &frame), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_minimap_project(TestCaseContext *ctx)
{
    Vec2 sp = {0};
    bool in_b = false;
    UiRect r = { 0.0f, 0.0f, 100.0f, 100.0f };
    Vec3 player = vec3_create(10.0f, 0.0f, 20.0f);

    TEST_CHECK_OK(ctx, fps_minimap_project_point(player, player, 50.0f, r, &sp, &in_b));
    TEST_CHECK_TRUE(ctx, in_b);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.x, 50.0f, TEST_FPS_MINIMAP_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.y, 50.0f, TEST_FPS_MINIMAP_EPSILON);

    Vec3 east = vec3_create(35.0f, 0.0f, 20.0f);
    TEST_CHECK_OK(ctx, fps_minimap_project_point(east, player, 50.0f, r, &sp, &in_b));
    TEST_CHECK_TRUE(ctx, in_b);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.x, 75.0f, TEST_FPS_MINIMAP_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.y, 50.0f, TEST_FPS_MINIMAP_EPSILON);

    Vec3 far_away = vec3_create(200.0f, 0.0f, 20.0f);
    TEST_CHECK_OK(ctx, fps_minimap_project_point(far_away, player, 50.0f, r, &sp, &in_b));
    TEST_CHECK_FALSE(ctx, in_b);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.x, 100.0f, TEST_FPS_MINIMAP_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, sp.y, 50.0f, TEST_FPS_MINIMAP_EPSILON);
}

static void test_minimap_frame(TestCaseContext *ctx)
{
    UiRect r = { 10.0f, 10.0f, 80.0f, 80.0f };
    FpsRenderSnapshot snapshot = {0};
    snapshot.player.position = vec3_create(0.0f, 0.0f, 0.0f);
    snapshot.player.yaw_degrees = 90.0f;

    snapshot.monster_count = 2U;
    snapshot.monsters[0].position = vec3_create(5.0f, 0.0f, 5.0f);
    snapshot.monsters[0].is_active = true;
    snapshot.monsters[0].health = 100U;
    snapshot.monsters[0].monster_kind = FPS_MONSTER_ZOMBIE;
    snapshot.monsters[1].position = vec3_create(100.0f, 0.0f, 100.0f);
    snapshot.monsters[1].is_active = false;
    snapshot.monsters[1].health = 0U;

    snapshot.weapon_pickups.items[0].position = vec3_create(2.0f, 0.0f, -3.0f);
    snapshot.weapon_pickups.items[0].is_active = true;
    snapshot.weapon_pickups.items[0].weapon_type = FPS_WEAPON_AK47;

    FpsMinimapFrame frame = {0};
    TEST_CHECK_OK(ctx, fps_minimap_build_frame(&snapshot, r, &frame));
    TEST_CHECK_FLOAT_NEAR(ctx, frame.center.x, 50.0f, TEST_FPS_MINIMAP_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, frame.center.y, 50.0f, TEST_FPS_MINIMAP_EPSILON);
    TEST_CHECK_U32_EQ(ctx, frame.blip_count, 2U);
    TEST_CHECK_U32_EQ(ctx, frame.blips[0].kind, FPS_MINIMAP_BLIP_KIND_MONSTER);
    TEST_CHECK_U32_EQ(ctx, frame.blips[1].kind, FPS_MINIMAP_BLIP_KIND_PICKUP);
}

void test_fps_minimap_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_MINIMAP_CASE_GUARDS, test_minimap_guards },
        { TEST_FPS_MINIMAP_CASE_PROJECT, test_minimap_project },
        { TEST_FPS_MINIMAP_CASE_FRAME, test_minimap_frame }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_MINIMAP_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
