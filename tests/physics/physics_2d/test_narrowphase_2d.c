#include "physics/physics_2d/test_narrowphase_2d.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "math/ray3.h"
#include "physics/physics_2d/narrowphase_2d.h"
#include "physics/physics_2d/test_narrowphase_2d_defs.h"

static void test_narrowphase_circle_circle(TestCaseContext *ctx)
{
    Collider2DComponent c1;
    Collider2DComponent c2;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&c1, TEST_NP_RADIUS, TEST_NP_LAYER, false));
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&c2, TEST_NP_RADIUS, TEST_NP_LAYER, false));

    ContactManifold2D manifold;
    bool has_contact = false;
    Vec2 pos1 = vec2_zero();
    Vec2 pos2 = vec2_create(TEST_NP_OFFSET_OVERLAP, PHYSICS_2D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_2d_collide(&c1, pos1, PHYSICS_2D_FLOAT_ZERO, &c2, pos2, PHYSICS_2D_FLOAT_ZERO, &manifold, &has_contact));
    TEST_CHECK_TRUE(ctx, has_contact);
    TEST_CHECK_U32_EQ(ctx, manifold.point_count, PHYSICS_2D_U32_ONE);
    TEST_CHECK_FLOAT_NEAR(ctx, manifold.penetrations[PHYSICS_2D_IDX_ZERO], (TEST_NP_RADIUS + TEST_NP_RADIUS) - TEST_NP_OFFSET_OVERLAP, PHYSICS_2D_EPSILON);

    Vec2 pos_far = vec2_create(TEST_NP_OFFSET_SEPARATE, PHYSICS_2D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, narrowphase_2d_collide(&c1, pos1, PHYSICS_2D_FLOAT_ZERO, &c2, pos_far, PHYSICS_2D_FLOAT_ZERO, &manifold, &has_contact));
    TEST_CHECK_FALSE(ctx, has_contact);
}

static void test_narrowphase_box_box(TestCaseContext *ctx)
{
    Collider2DComponent b1;
    Collider2DComponent b2;
    Vec2 extents = vec2_create(TEST_NP_BOX_EXTENT, TEST_NP_BOX_EXTENT);
    TEST_CHECK_OK(ctx, collider_2d_create_box(&b1, extents, TEST_NP_LAYER, false));
    TEST_CHECK_OK(ctx, collider_2d_create_box(&b2, extents, TEST_NP_LAYER, false));

    ContactManifold2D manifold;
    bool has_contact = false;
    Vec2 pos1 = vec2_zero();
    Vec2 pos2 = vec2_create(TEST_NP_OFFSET_OVERLAP, PHYSICS_2D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_2d_collide(&b1, pos1, PHYSICS_2D_FLOAT_ZERO, &b2, pos2, PHYSICS_2D_FLOAT_ZERO, &manifold, &has_contact));
    TEST_CHECK_TRUE(ctx, has_contact);
    TEST_CHECK_U32_EQ(ctx, manifold.point_count, PHYSICS_2D_U32_ONE);

    Vec2 pos_far = vec2_create(TEST_NP_OFFSET_SEPARATE, PHYSICS_2D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, narrowphase_2d_collide(&b1, pos1, PHYSICS_2D_FLOAT_ZERO, &b2, pos_far, PHYSICS_2D_FLOAT_ZERO, &manifold, &has_contact));
    TEST_CHECK_FALSE(ctx, has_contact);
}

static void test_narrowphase_raycast_circle_and_box(TestCaseContext *ctx)
{
    Collider2DComponent c;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&c, TEST_NP_RADIUS, TEST_NP_LAYER, false));

    Ray3 ray = ray3_create(
        vec3_create(TEST_NP_RAY_ORIGIN_X, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ZERO));

    PhysicsRayHit3D hit;
    TEST_CHECK_OK(ctx, narrowphase_2d_raycast(&c, vec2_zero(), PHYSICS_2D_FLOAT_ZERO, ray, TEST_NP_RAY_DIST, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, -TEST_NP_RAY_ORIGIN_X - TEST_NP_RADIUS, PHYSICS_2D_EPSILON);

    Collider2DComponent b;
    Vec2 extents = vec2_create(TEST_NP_BOX_EXTENT, TEST_NP_BOX_EXTENT);
    TEST_CHECK_OK(ctx, collider_2d_create_box(&b, extents, TEST_NP_LAYER, false));

    TEST_CHECK_OK(ctx, narrowphase_2d_raycast(&b, vec2_zero(), PHYSICS_2D_FLOAT_ZERO, ray, TEST_NP_RAY_DIST, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, -TEST_NP_RAY_ORIGIN_X - TEST_NP_BOX_EXTENT, PHYSICS_2D_EPSILON);
}

static const TestCaseDesc NARROWPHASE_CASES[] = {
    { TEST_NARROWPHASE_CASE_CIRC, test_narrowphase_circle_circle },
    { TEST_NARROWPHASE_CASE_BOX, test_narrowphase_box_box },
    { TEST_NARROWPHASE_CASE_RAY, test_narrowphase_raycast_circle_and_box }
};

void test_narrowphase_2d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_NARROWPHASE_SUITE,
        .cases = NARROWPHASE_CASES,
        .case_count = sizeof(NARROWPHASE_CASES) / sizeof(NARROWPHASE_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
