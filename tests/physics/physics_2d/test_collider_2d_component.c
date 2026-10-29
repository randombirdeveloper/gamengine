#include "physics/physics_2d/test_collider_2d_component.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_2d/test_collider_2d_component_defs.h"

static void test_rigidbody_init_and_impulses(TestCaseContext *ctx)
{
    RigidBody2DComponent body;
    TEST_CHECK_RESULT(ctx, rigidbody_2d_init(NULL, BODY_TYPE_2D_DYNAMIC, TEST_COLLIDER_MASS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rigidbody_2d_init(&body, BODY_TYPE_2D_DYNAMIC, TEST_COLLIDER_MASS));
    TEST_CHECK_TRUE(ctx, body.type == BODY_TYPE_2D_DYNAMIC);
    TEST_CHECK_FLOAT_NEAR(ctx, body.mass, TEST_COLLIDER_MASS, PHYSICS_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, body.inv_mass, PHYSICS_2D_FLOAT_ONE / TEST_COLLIDER_MASS, PHYSICS_2D_EPSILON);

    rigidbody_2d_apply_force(&body, vec2_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO));
    TEST_CHECK_FLOAT_NEAR(ctx, body.force.x, PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_EPSILON);

    rigidbody_2d_apply_impulse(&body, vec2_create(TEST_COLLIDER_MASS, PHYSICS_2D_FLOAT_ZERO), vec2_zero());
    TEST_CHECK_FLOAT_NEAR(ctx, body.linear_velocity.x, PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_EPSILON);

    RigidBody2DComponent static_body;
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&static_body, BODY_TYPE_2D_STATIC, PHYSICS_2D_FLOAT_ZERO));
    TEST_CHECK_FLOAT_NEAR(ctx, static_body.mass, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, static_body.inv_mass, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_EPSILON);
}

static void test_collider_creation_and_aabb(TestCaseContext *ctx)
{
    Collider2DComponent circle_col;
    TEST_CHECK_RESULT(ctx, collider_2d_create_circle(NULL, TEST_COLLIDER_RADIUS, TEST_COLLIDER_LAYER, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_2d_create_circle(&circle_col, -PHYSICS_2D_FLOAT_ONE, TEST_COLLIDER_LAYER, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&circle_col, TEST_COLLIDER_RADIUS, TEST_COLLIDER_LAYER, false));
    TEST_CHECK_TRUE(ctx, circle_col.shape_type == COLLIDER_SHAPE_2D_CIRCLE);

    AABB3 aabb;
    TEST_CHECK_OK(ctx, collider_2d_compute_aabb(&circle_col, vec2_zero(), PHYSICS_2D_FLOAT_ZERO, &aabb));
    TEST_CHECK_FLOAT_NEAR(ctx, aabb.min.x, -TEST_COLLIDER_RADIUS, PHYSICS_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, aabb.max.x, TEST_COLLIDER_RADIUS, PHYSICS_2D_EPSILON);

    Collider2DComponent box_col;
    Vec2 extents = vec2_create(TEST_COLLIDER_EXTENT_X, TEST_COLLIDER_EXTENT_Y);
    TEST_CHECK_OK(ctx, collider_2d_create_box(&box_col, extents, TEST_COLLIDER_LAYER, false));
    TEST_CHECK_TRUE(ctx, box_col.shape_type == COLLIDER_SHAPE_2D_BOX);
    TEST_CHECK_U32_EQ(ctx, box_col.vertex_count, PHYSICS_2D_U32_FOUR);

    TEST_CHECK_OK(ctx, collider_2d_compute_aabb(&box_col, vec2_zero(), PHYSICS_2D_FLOAT_ZERO, &aabb));
    TEST_CHECK_FLOAT_NEAR(ctx, aabb.min.x, -TEST_COLLIDER_EXTENT_X, PHYSICS_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, aabb.max.x, TEST_COLLIDER_EXTENT_X, PHYSICS_2D_EPSILON);

    Collider2DComponent poly_col;
    Vec2 tri_verts[TEST_COLLIDER_POLY_COUNT] = {
        vec2_create(-PHYSICS_2D_FLOAT_ONE, -PHYSICS_2D_FLOAT_ONE),
        vec2_create(PHYSICS_2D_FLOAT_ONE, -PHYSICS_2D_FLOAT_ONE),
        vec2_create(PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ONE)
    };
    TEST_CHECK_OK(ctx, collider_2d_create_polygon(&poly_col, tri_verts, TEST_COLLIDER_POLY_COUNT, TEST_COLLIDER_LAYER, false));
    TEST_CHECK_TRUE(ctx, poly_col.shape_type == COLLIDER_SHAPE_2D_POLYGON);
    TEST_CHECK_U32_EQ(ctx, poly_col.vertex_count, TEST_COLLIDER_POLY_COUNT);
}

static const TestCaseDesc COLLIDER_2D_CASES[] = {
    { TEST_COLLIDER_2D_CASE_INIT, test_rigidbody_init_and_impulses },
    { TEST_COLLIDER_2D_CASE_AABB, test_collider_creation_and_aabb }
};

void test_collider_2d_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_COLLIDER_2D_SUITE,
        .cases = COLLIDER_2D_CASES,
        .case_count = sizeof(COLLIDER_2D_CASES) / sizeof(COLLIDER_2D_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
