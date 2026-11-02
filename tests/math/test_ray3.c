#include "math/test_ray3.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/ray3.h"
#include "math/vec3.h"
#include "math/aabb3.h"
#include "math/scalar_ops.h"
#include "math/test_ray3_defs.h"

static void test_plane_and_sphere_intersection(TestCaseContext *ctx)
{
    Vec3 origin = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_RAY3_ORIGIN_Z);
    Vec3 dir = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Ray3 ray = ray3_create(origin, dir);

    Plane3 plane;
    plane.normal = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, -MATH_ONE_F32);
    plane.distance = TEST_RAY3_PLANE_DIST;

    float plane_t = MATH_ZERO_F32;
    bool plane_hit = ray3_intersect_plane(ray, plane, &plane_t);
    TEST_CHECK_TRUE(ctx, plane_hit);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(plane_t, TEST_RAY3_EXPECTED_PLANE_T, TEST_RAY3_TOLERANCE));

    Plane3 parallel_plane;
    parallel_plane.normal = vec3_create(MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32);
    parallel_plane.distance = MATH_ZERO_F32;
    TEST_CHECK_TRUE(ctx, !ray3_intersect_plane(ray, parallel_plane, &plane_t));

    Vec3 sphere_center = vec3_zero();
    float sphere_t = MATH_ZERO_F32;
    bool sphere_hit = ray3_intersect_sphere(ray, sphere_center, TEST_RAY3_SPHERE_RADIUS, &sphere_t);
    TEST_CHECK_TRUE(ctx, sphere_hit);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(sphere_t, TEST_RAY3_EXPECTED_SPHERE_T, TEST_RAY3_TOLERANCE));

    Vec3 missed_sphere_center = vec3_create(TEST_RAY3_EXPECTED_PLANE_T, MATH_ZERO_F32, MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, !ray3_intersect_sphere(ray, missed_sphere_center, TEST_RAY3_SPHERE_RADIUS, &sphere_t));
}

static void test_aabb_intersection(TestCaseContext *ctx)
{
    Vec3 origin = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_RAY3_ORIGIN_Z);
    Vec3 dir = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Ray3 ray = ray3_create(origin, dir);

    Vec3 b_min = vec3_create(TEST_RAY3_AABB_MIN, TEST_RAY3_AABB_MIN, TEST_RAY3_AABB_MIN);
    Vec3 b_max = vec3_create(TEST_RAY3_AABB_MAX, TEST_RAY3_AABB_MAX, TEST_RAY3_AABB_MAX);
    AABB3 box = aabb3_create(b_min, b_max);

    float t_min = MATH_ZERO_F32;
    float t_max = MATH_ZERO_F32;
    bool hit = ray3_intersect_aabb(ray, box, &t_min, &t_max);
    TEST_CHECK_TRUE(ctx, hit);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t_min, TEST_RAY3_EXPECTED_AABB_TMIN, TEST_RAY3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t_max, TEST_RAY3_EXPECTED_AABB_TMAX, TEST_RAY3_TOLERANCE));

    Ray3 missed_ray = ray3_create(
        vec3_create(TEST_RAY3_EXPECTED_PLANE_T, MATH_ZERO_F32, TEST_RAY3_ORIGIN_Z),
        dir);
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb(missed_ray, box, &t_min, &t_max));
}

static void test_aabb_contact(TestCaseContext *ctx)
{
    AABB3 box = aabb3_create(vec3_create(TEST_RAY3_AABB_MIN, TEST_RAY3_AABB_MIN, TEST_RAY3_AABB_MIN),
        vec3_create(TEST_RAY3_AABB_MAX, TEST_RAY3_AABB_MAX, TEST_RAY3_AABB_MAX));
    Ray3 ray = ray3_create(vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, -TEST_RAY3_LONG_DISTANCE),
        vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32));
    Ray3AabbContact contact = {0};
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb_contact(ray, box, true, &contact));
    TEST_CHECK_TRUE(ctx, contact.normal.z == -MATH_ONE_F32);
    float entry = MATH_ZERO_F32;
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb(ray, box, &entry, NULL));
    TEST_CHECK_TRUE(ctx, entry == TEST_RAY3_LONG_DISTANCE - MATH_ONE_F32);
    ray.origin.x = TEST_RAY3_AABB_MAX;
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb_contact(ray, box, true, NULL));
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb_contact(ray, box, false, NULL));
    ray.origin = vec3_create(TEST_RAY3_AABB_MAX, MATH_ZERO_F32, MATH_ZERO_F32);
    ray.direction = vec3_create(-MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb_contact(ray, box, false, &contact));
    TEST_CHECK_TRUE(ctx, contact.entry == DOUBLE_ZERO && contact.normal.x == MATH_ONE_F32);
    ray.origin = vec3_zero();
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb_contact(ray, box, true, &contact));
    TEST_CHECK_TRUE(ctx, contact.entry < DOUBLE_ZERO && contact.exit > DOUBLE_ZERO);
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb(ray, box, &entry, NULL));
    TEST_CHECK_TRUE(ctx, entry == MATH_ZERO_F32);
    ray.origin = vec3_create(MATH_ZERO_F32, TEST_RAY3_ORIGIN_Z, MATH_ZERO_F32);
    ray.direction = vec3_create(MATH_ZERO_F32, TEST_RAY3_TINY_DIRECTION, MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, ray3_intersect_aabb_contact(ray, box, false, &contact));
    TEST_CHECK_TRUE(ctx, contact.normal.y == -MATH_ONE_F32 && contact.entry > (double)TEST_RAY3_LONG_DISTANCE);
    ray.direction.y = NAN;
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb_contact(ray, box, true, &contact));
    ray.direction = vec3_zero();
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb_contact(ray, box, true, &contact));
    ray.direction.y = MATH_ONE_F32;
    ray.origin.y = NAN;
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb_contact(ray, box, true, &contact));
    ray.origin = vec3_zero();
    box.max.y = TEST_RAY3_AABB_MIN - MATH_ONE_F32;
    TEST_CHECK_TRUE(ctx, !ray3_intersect_aabb_contact(ray, box, true, &contact));
}

static const TestCaseDesc k_ray3_cases[] = {
    {TEST_CASE_RAY3_PLANE_SPHERE, test_plane_and_sphere_intersection},
    {TEST_CASE_RAY3_AABB, test_aabb_intersection},
    {TEST_CASE_RAY3_CONTACT, test_aabb_contact}};

void test_ray3_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RAY3_SUITE_NAME;
    suite.cases = k_ray3_cases;
    suite.case_count = sizeof(k_ray3_cases) / sizeof(k_ray3_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
