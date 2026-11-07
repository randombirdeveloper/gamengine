#include "game/test_fps_surface_query.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_surface_query_defs.h"
#include "game/test_fps_hospital_geometry_defs.h"
#include "math/scalar_ops.h"
static void test_surfaces(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    FpsSurfaceList closed = {0};
    FpsSurfaceList opened = {0};
    TEST_CHECK_OK(context, fps_surface_query_room(&hospital, FPS_U32_ZERO, &closed));
    hospital.doors[FPS_U32_ZERO].is_open = true;
    TEST_CHECK_OK(context, fps_surface_query_room(&hospital, FPS_U32_ZERO, &opened));
    for (size_t index = FPS_SZ_ZERO; index < opened.count; index += FPS_SZ_ONE) {
        FpsWorldSurface receiver = {0};
        const FpsWorldSurface *surface = &opened.entries[index];
        AABB3 transformed = aabb3_transform(surface->local_bounds, surface->transform);
        TEST_CHECK_FLOAT_NEAR(context, vec3_distance_sq(transformed.min, surface->bounds.min), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, vec3_distance_sq(transformed.max, surface->bounds.max), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_OK(context, fps_surface_query_receiver(&hospital, opened.entries[index].receiver, &receiver));
        TEST_CHECK_U32_EQ(context, receiver.material, opened.entries[index].material);
        FpsObjectRef stale = receiver.receiver;
        stale.generation += FPS_U32_ONE;
        TEST_CHECK_RESULT(context, fps_surface_query_receiver(&hospital, stale, &receiver), ENGINE_RESULT_ERR_NOT_FOUND);
        bool matched = false;
        for (size_t prior = FPS_SZ_ZERO; prior < closed.count; prior += FPS_SZ_ONE) {
            if (closed.entries[prior].receiver.index == receiver.receiver.index && closed.entries[prior].kind == receiver.kind) {
                matched = true;
                TEST_CHECK_FLOAT_NEAR(context, closed.entries[prior].bounds.min.x, receiver.bounds.min.x, MATH_EPSILON_F32);
            }
        }
        TEST_CHECK_TRUE(context, matched);
    }
    hospital.doors[FPS_U32_ZERO].is_open = false;
    Vec3 origin = hospital.rooms[FPS_U32_ZERO].center;
    origin.y = TEST_HOSPITAL_EYE_HEIGHT;
    FpsSurfaceHit hit = {0};
    Ray3 ray = ray3_create(origin, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, ray, TEST_HOSPITAL_RAY_LENGTH, &hit));
    TEST_CHECK_TRUE(context, hit.hit);
    TEST_CHECK_U32_EQ(context, hit.surface.kind, FPS_SURFACE_DOOR);
    TEST_CHECK_U32_EQ(context, hit.surface.material, FPS_MATERIAL_WOOD);
    TEST_CHECK_FLOAT_NEAR(context, vec3_length(hit.normal), FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_TRUE(context, vec3_dot(hit.normal, ray.direction) < FPS_F32_ZERO);
    TEST_CHECK_RESULT(context, fps_surface_query_ray(NULL, ray, TEST_HOSPITAL_RAY_LENGTH, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_surface_query_ray(&hospital, ray, NAN, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_surface_query_ray(&hospital, (Ray3){0}, FPS_F32_ONE, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_surface_query_room(&hospital, FPS_HOSPITAL_ROOM_COUNT, &opened), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_surface_query_room(NULL, FPS_U32_ZERO, &opened), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_surface_query_receiver(NULL, hit.surface.receiver, &closed.entries[FPS_U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}
void test_fps_surface_query_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_SURFACE_CASE, test_surfaces}};
    TestSuiteDesc suite = {TEST_SURFACE_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
