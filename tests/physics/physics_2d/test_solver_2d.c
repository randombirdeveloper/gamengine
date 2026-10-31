#include "physics/physics_2d/test_solver_2d.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "physics/physics_2d/solver_2d.h"
#include "physics/physics_2d/test_solver_2d_defs.h"

static void test_solver_velocity_collision(TestCaseContext *ctx)
{
    RigidBody2DComponent bodies[TEST_SOLVER_BODY_COUNT];
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&bodies[PHYSICS_2D_IDX_ZERO], BODY_TYPE_2D_DYNAMIC, TEST_SOLVER_MASS));
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&bodies[PHYSICS_2D_IDX_ONE], BODY_TYPE_2D_DYNAMIC, TEST_SOLVER_MASS));

    bodies[PHYSICS_2D_IDX_ZERO].position = vec2_create(-PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    bodies[PHYSICS_2D_IDX_ZERO].linear_velocity = vec2_create(TEST_SOLVER_SPEED, PHYSICS_2D_FLOAT_ZERO);

    bodies[PHYSICS_2D_IDX_ONE].position = vec2_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    bodies[PHYSICS_2D_IDX_ONE].linear_velocity = vec2_create(-TEST_SOLVER_SPEED, PHYSICS_2D_FLOAT_ZERO);

    ContactManifold2D m;
    memset(&m, (int)PHYSICS_2D_U32_ZERO, sizeof(ContactManifold2D));
    m.body_a = PHYSICS_2D_IDX_ZERO;
    m.body_b = PHYSICS_2D_IDX_ONE;
    m.normal = vec2_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    m.point_count = PHYSICS_2D_U32_ONE;
    m.points[PHYSICS_2D_IDX_ZERO] = vec2_zero();
    m.penetrations[PHYSICS_2D_IDX_ZERO] = TEST_SOLVER_PENETRATION;
    m.friction = PHYSICS_2D_DEFAULT_FRICTION;
    m.restitution = PHYSICS_2D_FLOAT_ZERO;

    TEST_CHECK_OK(ctx, solver_2d_solve_velocities(
        bodies, TEST_SOLVER_BODY_COUNT,
        &m, TEST_SOLVER_CONTACT_COUNT,
        TEST_SOLVER_DT, TEST_SOLVER_ITERS));

    TEST_CHECK_TRUE(ctx, bodies[PHYSICS_2D_IDX_ZERO].linear_velocity.x <= PHYSICS_2D_FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, bodies[PHYSICS_2D_IDX_ONE].linear_velocity.x >= PHYSICS_2D_FLOAT_ZERO);
}

static void test_solver_position_penetration(TestCaseContext *ctx)
{
    RigidBody2DComponent bodies[TEST_SOLVER_BODY_COUNT];
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&bodies[PHYSICS_2D_IDX_ZERO], BODY_TYPE_2D_DYNAMIC, TEST_SOLVER_MASS));
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&bodies[PHYSICS_2D_IDX_ONE], BODY_TYPE_2D_DYNAMIC, TEST_SOLVER_MASS));

    bodies[PHYSICS_2D_IDX_ZERO].position = vec2_create(-PHYSICS_2D_FLOAT_HALF, PHYSICS_2D_FLOAT_ZERO);
    bodies[PHYSICS_2D_IDX_ONE].position = vec2_create(PHYSICS_2D_FLOAT_HALF, PHYSICS_2D_FLOAT_ZERO);

    ContactManifold2D m;
    memset(&m, (int)PHYSICS_2D_U32_ZERO, sizeof(ContactManifold2D));
    m.body_a = PHYSICS_2D_IDX_ZERO;
    m.body_b = PHYSICS_2D_IDX_ONE;
    m.normal = vec2_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    m.point_count = PHYSICS_2D_U32_ONE;
    m.points[PHYSICS_2D_IDX_ZERO] = vec2_zero();
    m.penetrations[PHYSICS_2D_IDX_ZERO] = TEST_SOLVER_PENETRATION;

    TEST_CHECK_OK(ctx, solver_2d_solve_velocities(
        bodies, TEST_SOLVER_BODY_COUNT,
        &m, TEST_SOLVER_CONTACT_COUNT,
        TEST_SOLVER_DT, TEST_SOLVER_ITERS));
    TEST_CHECK_FLOAT_NEAR(ctx, bodies[PHYSICS_2D_IDX_ZERO].linear_velocity.x, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, bodies[PHYSICS_2D_IDX_ONE].linear_velocity.x, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_EPSILON);

    TEST_CHECK_OK(ctx, solver_2d_solve_positions(
        bodies, TEST_SOLVER_BODY_COUNT,
        &m, TEST_SOLVER_CONTACT_COUNT,
        TEST_SOLVER_ITERS));

    float dist_after = bodies[PHYSICS_2D_IDX_ONE].position.x - bodies[PHYSICS_2D_IDX_ZERO].position.x;
    TEST_CHECK_TRUE(ctx, dist_after > PHYSICS_2D_FLOAT_ONE);
}

static const TestCaseDesc SOLVER_CASES[] = {
    { TEST_SOLVER_CASE_VEL, test_solver_velocity_collision },
    { TEST_SOLVER_CASE_POS, test_solver_position_penetration }
};

void test_solver_2d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_SOLVER_SUITE,
        .cases = SOLVER_CASES,
        .case_count = sizeof(SOLVER_CASES) / sizeof(SOLVER_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
