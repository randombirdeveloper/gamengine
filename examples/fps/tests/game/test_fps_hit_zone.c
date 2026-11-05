#include "game/test_fps_hit_zone.h"
#include "game/fps_hit_zone.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "framework/test_assertions.h"
#include "game/test_fps_hit_zone_defs.h"

static void test_hit_zone_invalid(TestCaseContext *ctx)
{
    AABB3 box = {
        vec3_create(-TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MIN_Y, -TEST_HIT_ZONE_BOUNDS_SPAN),
        vec3_create(TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MAX_Y, TEST_HIT_ZONE_BOUNDS_SPAN)
    };
    Vec3 point = vec3_create(FLOAT_ZERO, TEST_HIT_ZONE_HEAD_Y, FLOAT_ZERO);
    uint32_t zone = FPS_HIT_ZONE_BODY;
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, TEST_HIT_ZONE_FRACTION, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, FLOAT_ZERO, &zone), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, -FPS_F32_ONE, &zone), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, FPS_F32_ONE, &zone), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_hit_zone_head(TestCaseContext *ctx)
{
    AABB3 box = {
        vec3_create(-TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MIN_Y, -TEST_HIT_ZONE_BOUNDS_SPAN),
        vec3_create(TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MAX_Y, TEST_HIT_ZONE_BOUNDS_SPAN)
    };
    Vec3 point = vec3_create(FLOAT_ZERO, TEST_HIT_ZONE_HEAD_Y, FLOAT_ZERO);
    uint32_t zone = FPS_HIT_ZONE_BODY;
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, TEST_HIT_ZONE_FRACTION, &zone), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, zone == FPS_HIT_ZONE_HEAD);
}

static void test_hit_zone_body(TestCaseContext *ctx)
{
    AABB3 box = {
        vec3_create(-TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MIN_Y, -TEST_HIT_ZONE_BOUNDS_SPAN),
        vec3_create(TEST_HIT_ZONE_BOUNDS_SPAN, TEST_HIT_ZONE_BOUNDS_MAX_Y, TEST_HIT_ZONE_BOUNDS_SPAN)
    };
    Vec3 point = vec3_create(FLOAT_ZERO, TEST_HIT_ZONE_BODY_Y, FLOAT_ZERO);
    uint32_t zone = FPS_HIT_ZONE_HEAD;
    TEST_CHECK_RESULT(ctx, fps_hit_zone_classify(box, point, TEST_HIT_ZONE_FRACTION, &zone), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, zone == FPS_HIT_ZONE_BODY);
}

static void test_hit_zone_mult(TestCaseContext *ctx)
{
    float mult_head = fps_hit_zone_multiplier(FPS_HIT_ZONE_HEAD, TEST_HIT_ZONE_SCALE);
    TEST_CHECK_TRUE(ctx, mult_head == TEST_HIT_ZONE_SCALE);
    float mult_body = fps_hit_zone_multiplier(FPS_HIT_ZONE_BODY, TEST_HIT_ZONE_SCALE);
    TEST_CHECK_TRUE(ctx, mult_body == FPS_HIT_ZONE_BODY_SCALE);
    float mult_zero = fps_hit_zone_multiplier(FPS_HIT_ZONE_HEAD, FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, mult_zero == FPS_HIT_ZONE_BODY_SCALE);
}

static const TestCaseDesc k_hit_zone_cases[] = {
    {TEST_FPS_HIT_ZONE_CASE_INVALID, test_hit_zone_invalid},
    {TEST_FPS_HIT_ZONE_CASE_HEAD, test_hit_zone_head},
    {TEST_FPS_HIT_ZONE_CASE_BODY, test_hit_zone_body},
    {TEST_FPS_HIT_ZONE_CASE_MULT, test_hit_zone_mult}
};

void test_fps_hit_zone_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_HIT_ZONE_SUITE;
    suite.cases = k_hit_zone_cases;
    suite.case_count = sizeof(k_hit_zone_cases) / sizeof(k_hit_zone_cases[0]);
    test_runner_register_suite(runner, &suite);
}
