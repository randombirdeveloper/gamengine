#include "game/test_fps_monster_visuals.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_monster_visuals.h"
#include "game/fps_combat.h"
#include "game/test_fps_monster_visuals_defs.h"
#include "math/math_defs.h"

static void test_profiles_and_anchors(TestCaseContext *ctx)
{
    FpsMonsterVisualProfile zombie_prof = {0};
    FpsMonsterVisualProfile crawler_prof = {0};
    FpsMonsterVisualProfile tank_prof = {0};

    TEST_CHECK_OK(ctx, fps_monster_visuals_get_profile(FPS_MONSTER_ZOMBIE, &zombie_prof));
    TEST_CHECK_OK(ctx, fps_monster_visuals_get_profile(FPS_MONSTER_CRAWLER, &crawler_prof));
    TEST_CHECK_OK(ctx, fps_monster_visuals_get_profile(FPS_MONSTER_TANK, &tank_prof));

    TEST_CHECK_TRUE(ctx, crawler_prof.eye_height < zombie_prof.eye_height);
    TEST_CHECK_TRUE(ctx, crawler_prof.body_height < zombie_prof.body_height);
    TEST_CHECK_TRUE(ctx, tank_prof.eye_height > zombie_prof.eye_height);
    TEST_CHECK_TRUE(ctx, tank_prof.body_height > zombie_prof.body_height);
    TEST_CHECK_TRUE(ctx, tank_prof.body_radius > zombie_prof.body_radius);

    TEST_CHECK_NOT_NULL(ctx, zombie_prof.mesh_key);
    TEST_CHECK_NOT_NULL(ctx, zombie_prof.skel_key);
    TEST_CHECK_NOT_NULL(ctx, zombie_prof.idle_clip);
    TEST_CHECK_NOT_NULL(ctx, zombie_prof.walk_clip);

    Vec3 base = vec3_create(MATH_ZERO_F32, TEST_MONSTER_BASE_POS_Y, MATH_ZERO_F32);
    Vec3 anchor = vec3_zero();
    TEST_CHECK_OK(ctx, fps_monster_visuals_get_head_anchor(FPS_MONSTER_ZOMBIE, base, &anchor));
    TEST_CHECK_FLOAT_NEAR(ctx, anchor.y, TEST_MONSTER_BASE_POS_Y + zombie_prof.head_anchor_y, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_monster_visuals_get_head_anchor(FPS_MONSTER_CRAWLER, base, &anchor));
    TEST_CHECK_FLOAT_NEAR(ctx, anchor.y, TEST_MONSTER_BASE_POS_Y + crawler_prof.head_anchor_y, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_monster_visuals_get_head_anchor(FPS_MONSTER_TANK, base, &anchor));
    TEST_CHECK_FLOAT_NEAR(ctx, anchor.y, TEST_MONSTER_BASE_POS_Y + tank_prof.head_anchor_y, MATH_EPSILON_F32);
    for (uint32_t kind = U32_ZERO; kind < FPS_MONSTER_KIND_COUNT; kind += U32_ONE) {
        FpsMonster monster = {0};
        FpsMonsterVisualProfile profile = {0};
        TEST_CHECK_OK(ctx, fps_monster_init(&monster, kind, base, FPS_F32_ZERO));
        TEST_CHECK_OK(ctx, fps_monster_visuals_get_profile(kind, &profile));
        TEST_CHECK_TRUE(ctx, profile.head_anchor_y >= profile.body_height);
        AABB3 bounds = fps_combat_monster_bounds(&monster);
        TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.y - bounds.min.y, profile.body_height, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.y, base.y, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.x - bounds.min.x, profile.body_radius * FPS_F32_TWO, MATH_EPSILON_F32);
    }
}

static void test_invalid_argument_guards(TestCaseContext *ctx)
{
    FpsMonsterVisualProfile prof = {0};
    Vec3 anchor = vec3_zero();
    Vec3 base = vec3_zero();

    TEST_CHECK_RESULT(ctx, fps_monster_visuals_get_profile(TEST_MONSTER_KIND_INVALID, &prof), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_visuals_get_profile(FPS_MONSTER_ZOMBIE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, fps_monster_visuals_get_head_anchor(TEST_MONSTER_KIND_INVALID, base, &anchor), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_visuals_get_head_anchor(FPS_MONSTER_ZOMBIE, base, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_monster_visuals_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MONSTER_VISUALS_CASE_PROFILES, test_profiles_and_anchors},
        {TEST_MONSTER_VISUALS_CASE_GUARDS, test_invalid_argument_guards}
    };
    TestSuiteDesc suite = {TEST_MONSTER_VISUALS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
