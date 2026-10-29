#include "physics/physics_3d/test_solver_3d.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "physics/physics_3d/solver_3d.h"
#include "physics/physics_3d/test_solver_3d_defs.h"

static void test_solver_3d_velocity_resolution(TestCaseContext *ctx)
{
    RigidBody3DComponent bodies[2];
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&bodies[0], BODY_TYPE_3D_DYNAMIC, TEST_SOLVER_MASS_A));
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&bodies[1], BODY_TYPE_3D_DYNAMIC, TEST_SOLVER_MASS_B));

    bodies[0].linear_velocity = vec3_create(TEST_SOLVER_VEL_A, 0.0f, 0.0f);
    bodies[1].linear_velocity = vec3_create(TEST_SOLVER_VEL_B, 0.0f, 0.0f);

    ContactManifold3D m = {0};
    m.body_a = 0U;
    m.body_b = 1U;
    m.normal = vec3_create(1.0f, 0.0f, 0.0f);
    m.penetration = TEST_SOLVER_PENETRATION;
    m.restitution = 0.5f;
    m.friction = 0.2f;

    TEST_CHECK_OK(ctx, solver_3d_resolve_velocities(&m, 1U, bodies, TEST_SOLVER_ITERS));
    TEST_CHECK_TRUE(ctx, bodies[0].linear_velocity.x < 0.0f);
    TEST_CHECK_TRUE(ctx, bodies[1].linear_velocity.x > 0.0f);
}

static void test_solver_3d_position_resolution(TestCaseContext *ctx)
{
    RigidBody3DComponent bodies[2];
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&bodies[0], BODY_TYPE_3D_DYNAMIC, TEST_SOLVER_MASS_A));
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&bodies[1], BODY_TYPE_3D_DYNAMIC, TEST_SOLVER_MASS_B));

    Transform3D transforms[2];
    transforms[0] = transform3d_identity();
    transforms[1] = transform3d_identity();
    transforms[1].position = vec3_create(1.8f, 0.0f, 0.0f);

    ContactManifold3D m = {0};
    m.body_a = 0U;
    m.body_b = 1U;
    m.normal = vec3_create(1.0f, 0.0f, 0.0f);
    m.penetration = 0.2f;

    TEST_CHECK_OK(ctx, solver_3d_resolve_positions(&m, 1U, bodies, transforms, TEST_SOLVER_ITERS));
    TEST_CHECK_TRUE(ctx, transforms[0].position.x < 0.0f);
    TEST_CHECK_TRUE(ctx, transforms[1].position.x > 1.8f);

    TEST_CHECK_RESULT(ctx, solver_3d_resolve_velocities(NULL, 1U, bodies, TEST_SOLVER_ITERS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, solver_3d_resolve_positions(NULL, 1U, bodies, transforms, TEST_SOLVER_ITERS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc SOLVER_3D_CASES[] = {
    { TEST_SOLVER_3D_CASE_VELOCITY, test_solver_3d_velocity_resolution },
    { TEST_SOLVER_3D_CASE_POSITION, test_solver_3d_position_resolution }
};

void test_solver_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SOLVER_3D_SUITE_NAME;
    suite.cases = SOLVER_3D_CASES;
    suite.case_count = sizeof(SOLVER_3D_CASES) / sizeof(SOLVER_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
