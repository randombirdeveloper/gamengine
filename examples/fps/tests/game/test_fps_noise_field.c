#include "game/test_fps_noise_field.h"
#include <string.h>
#include "game/test_fps_tactical_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_noise_field.h"
#include "game/test_fps_noise_field_defs.h"

static void test_noise_init(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_noise_field_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsNoiseField field = {0};
    TEST_CHECK_OK(ctx, fps_noise_field_init(&field));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_noise_field_get_loudness(&field), 0.0f, 0.001f);
    TEST_CHECK_FALSE(ctx, fps_noise_field_is_frenzy(&field));
}

static void test_noise_shot(TestCaseContext *ctx)
{
    FpsNoiseField field = {0};
    TEST_CHECK_OK(ctx, fps_noise_field_init(&field));

    Vec3 pos = vec3_create(TEST_FPS_NOISE_SHOT_X, TEST_FPS_NOISE_SHOT_Y, TEST_FPS_NOISE_SHOT_Z);
    bool triggered = false;
    TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_GLOCK, pos, &triggered));

    TEST_CHECK_FLOAT_NEAR(ctx, fps_noise_field_get_loudness(&field), FPS_NOISE_SHOT_GLOCK, 0.001f);
    TEST_CHECK_FALSE(ctx, triggered);
    TEST_CHECK_FALSE(ctx, fps_noise_field_is_frenzy(&field));

    Vec3 last_pos = fps_noise_field_get_last_origin(&field);
    TEST_CHECK_FLOAT_NEAR(ctx, last_pos.x, TEST_FPS_NOISE_SHOT_X, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, last_pos.z, TEST_FPS_NOISE_SHOT_Z, 0.001f);
}

static void test_noise_frenzy(TestCaseContext *ctx)
{
    FpsNoiseField field = {0};
    TEST_CHECK_OK(ctx, fps_noise_field_init(&field));

    Vec3 pos = vec3_create(0.0f, 0.0f, 0.0f);
    bool triggered = false;

    TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_SHOTGUN, pos, &triggered));
    TEST_CHECK_FALSE(ctx, triggered);
    TEST_CHECK_FALSE(ctx, fps_noise_field_is_frenzy(&field));
    for (uint32_t index = U32_ONE; index < FPS_NOISE_REQUIRED_SHOTS; index += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_SHOTGUN, pos, &triggered));
    }
    TEST_CHECK_TRUE(ctx, triggered);
    TEST_CHECK_TRUE(ctx, fps_noise_field_is_frenzy(&field));
    TEST_CHECK_TRUE(ctx, fps_noise_field_get_loudness(&field) >= FPS_NOISE_FRENZY_THRESHOLD);
}

static void test_slow_shots(TestCaseContext *ctx)
{
    FpsNoiseField field = {0};
    TEST_CHECK_OK(ctx, fps_noise_field_init(&field));
    for (uint32_t index = U32_ZERO; index < FPS_NOISE_REQUIRED_SHOTS + U32_ONE; index += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_SNIPER, vec3_zero(), NULL));
        TEST_CHECK_FALSE(ctx, field.is_frenzy);
        TEST_CHECK_OK(ctx, fps_noise_field_update(&field, FPS_NOISE_RAPID_INTERVAL + FPS_NOISE_RAPID_INTERVAL));
    }
    TEST_CHECK_U32_EQ(ctx, field.rapid_shot_counter, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_KNIFE, vec3_zero(), NULL));
    TEST_CHECK_U32_EQ(ctx, field.rapid_shot_counter, U32_ZERO);
}

static void test_noise_decay(TestCaseContext *ctx)
{
    FpsNoiseField field = {0};
    TEST_CHECK_OK(ctx, fps_noise_field_init(&field));

    Vec3 pos = vec3_create(0.0f, 0.0f, 0.0f);
    TEST_CHECK_OK(ctx, fps_noise_field_add_shot(&field, FPS_WEAPON_AK47, pos, NULL));
    float loud_before = fps_noise_field_get_loudness(&field);

    TEST_CHECK_OK(ctx, fps_noise_field_update(&field, TEST_FPS_NOISE_DELTA_T));
    float loud_after = fps_noise_field_get_loudness(&field);
    TEST_CHECK_TRUE(ctx, loud_after < loud_before);

    for (uint32_t i = 0U; i < 10U; ++i) {
        TEST_CHECK_OK(ctx, fps_noise_field_update(&field, TEST_FPS_NOISE_DELTA_T));
    }
    TEST_CHECK_FALSE(ctx, fps_noise_field_is_frenzy(&field));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_noise_field_get_loudness(&field), 0.0f, 0.001f);

    TEST_CHECK_RESULT(ctx, fps_noise_field_update(NULL, 1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_noise_field_update(&field, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_noise_field_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_NOISE_FIELD_CASE_INIT, test_noise_init },
        { TEST_FPS_NOISE_FIELD_CASE_SHOT, test_noise_shot },
        { TEST_FPS_NOISE_FIELD_CASE_FRENZY, test_noise_frenzy },
        { TEST_FPS_NOISE_FIELD_CASE_DECAY, test_noise_decay },
        { TEST_TACTICAL_SLOW_SHOTS_CASE, test_slow_shots }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_NOISE_FIELD_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
