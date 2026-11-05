#include "game/test_fps_throwable_tuning.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_throwable_tuning.h"
#include "game/test_fps_throwable_tuning_defs.h"

static FpsThrowableTuning create_valid_tuning(void)
{
    FpsThrowableTuning t = {0};
    t.gravity = TEST_TUNING_GRAVITY;
    t.drag = TEST_TUNING_DRAG;
    t.bounce = TEST_TUNING_BOUNCE;
    t.floor_y = TEST_TUNING_FLOOR;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].throw_speed = TEST_TUNING_GRENADE_SPEED;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].upward_speed = TEST_TUNING_GRENADE_UP;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].fuse_seconds = TEST_TUNING_GRENADE_FUSE;
    t.kinds[FPS_THROWABLE_KIND_FLASH].throw_speed = TEST_TUNING_FLASH_SPEED;
    t.kinds[FPS_THROWABLE_KIND_FLASH].upward_speed = TEST_TUNING_FLASH_UP;
    t.kinds[FPS_THROWABLE_KIND_FLASH].fuse_seconds = TEST_TUNING_FLASH_FUSE;
    t.grenade_radius = TEST_TUNING_GRENADE_RADIUS;
    t.flash_radius = TEST_TUNING_FLASH_RADIUS;
    t.flash_seconds = TEST_TUNING_FLASH_SECONDS;
    t.model_scale = TEST_TUNING_SCALE;
    t.grenade_damage = TEST_TUNING_DAMAGE;
    t.initial_grenades = TEST_TUNING_COUNT;
    t.initial_flashes = TEST_TUNING_COUNT;
    t.flash.occluded_factor = TEST_TUNING_OCCLUDED;
    t.flash.facing_weight = TEST_TUNING_FACING;
    t.flash.monster_blind_seconds = TEST_TUNING_BLIND_SEC;
    t.flash.monster_blind_speed_factor = TEST_TUNING_BLIND_SPEED;
    t.flash.monster_blind_min_falloff = TEST_TUNING_BLIND_FALLOFF;
    t.feedback.grenade_light_radius = TEST_TUNING_LIGHT_RADIUS;
    t.feedback.grenade_light_seconds = TEST_TUNING_LIGHT_SEC;
    t.feedback.grenade_shake_amplitude_degrees = TEST_TUNING_SHAKE_AMP;
    t.feedback.grenade_shake_seconds = TEST_TUNING_SHAKE_SEC;
    t.feedback.grenade_shake_radius = TEST_TUNING_SHAKE_RAD;
    t.feedback.flash_light_radius = TEST_TUNING_FLASH_LIGHT;
    t.feedback.flash_sphere_seconds = TEST_TUNING_FLASH_SPHERE;
    t.feedback.audible_radius = TEST_TUNING_AUDIBLE_RAD;
    t.feedback.grenade_particle_count = TEST_TUNING_PARTICLES;
    return t;
}

static void test_valid(TestCaseContext *ctx)
{
    FpsThrowableTuning t = create_valid_tuning();
    TEST_CHECK_OK(ctx, fps_throwable_tuning_validate(&t));
    TEST_CHECK_RESULT(ctx, fps_throwable_tuning_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsThrowableTuning t = create_valid_tuning();
    t.kinds[FPS_THROWABLE_KIND_FLASH].throw_speed = 30.0f;
    TEST_CHECK_RESULT(ctx, fps_throwable_tuning_validate(&t), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    t = create_valid_tuning();
    t.kinds[FPS_THROWABLE_KIND_GRENADE].throw_speed = 1.0f;
    TEST_CHECK_RESULT(ctx, fps_throwable_tuning_validate(&t), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    t = create_valid_tuning();
    t.flash.occluded_factor = 2.0f;
    TEST_CHECK_RESULT(ctx, fps_throwable_tuning_validate(&t), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_travel(TestCaseContext *ctx)
{
    FpsThrowableTuning t = create_valid_tuning();
    float flash_dist = 0.0f;
    float grenade_dist = 0.0f;
    TEST_CHECK_OK(ctx, fps_throwable_tuning_travel_bound(&t, FPS_THROWABLE_KIND_FLASH, &flash_dist));
    TEST_CHECK_OK(ctx, fps_throwable_tuning_travel_bound(&t, FPS_THROWABLE_KIND_GRENADE, &grenade_dist));
    TEST_CHECK_TRUE(ctx, flash_dist <= t.flash_radius * FPS_THROWABLE_TUNING_FLASH_TRAVEL_MAX_RATIO);
    TEST_CHECK_TRUE(ctx, grenade_dist >= t.grenade_radius * FPS_THROWABLE_TUNING_GRENADE_TRAVEL_MIN_RATIO);
    TEST_CHECK_RESULT(ctx, fps_throwable_tuning_travel_bound(NULL, FPS_THROWABLE_KIND_FLASH, &flash_dist), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_throwable_tuning_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_THROWABLE_TUNING_CASE_VALID, test_valid},
        {TEST_FPS_THROWABLE_TUNING_CASE_INVALID, test_invalid},
        {TEST_FPS_THROWABLE_TUNING_CASE_TRAVEL, test_travel}
    };
    TestSuiteDesc suite = {TEST_FPS_THROWABLE_TUNING_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
