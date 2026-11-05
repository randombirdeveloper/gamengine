#include "game/test_fps_muzzle_effects.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_feedback_events.h"
#include "game/fps_muzzle_effects.h"
#include "game/fps_muzzle_effects_defs.h"
#include "game/fps_surface_query.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_muzzle_effects_defs.h"

static void test_shot(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event = {0};
    event.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event.kind = FPS_FEEDBACK_SHOT;
    event.weapon = FPS_WEAPON_AK47;
    event.origin = vec3_create(TEST_FPS_EFFECTS_ORIGIN_X, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_ORIGIN_Z);
    event.position = vec3_create(TEST_FPS_EFFECTS_ORIGIN_X, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_END_Z);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, effects.active_flash_count, U32_ONE);
    TEST_CHECK_U64_EQ(ctx, effects.tracers[INDEX_FIRST].shot_id, TEST_FPS_EFFECTS_SHOT_ID_A);
    TEST_CHECK_TRUE(ctx, effects.tracers[INDEX_FIRST].is_active);
    TEST_CHECK_TRUE(ctx, effects.flashes[INDEX_FIRST].is_active);
}

static void test_knife(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event = {0};
    event.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event.kind = FPS_FEEDBACK_SHOT;
    event.weapon = FPS_WEAPON_KNIFE;
    event.origin = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    event.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, effects.active_flash_count, U32_ZERO);
}

static void test_impact(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event = {0};
    event.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event.kind = FPS_FEEDBACK_IMPACT;
    event.material = FPS_MATERIAL_FLESH;
    event.position = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    event.normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_particle_count, FPS_EFFECTS_PARTICLES_PER_IMPACT);
    TEST_CHECK_U32_EQ(ctx, effects.particles[INDEX_FIRST].color, FPS_EFFECTS_COLOR_BLOOD);
}

static void test_overflow(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    for (uint32_t i = U32_ZERO; i < TEST_FPS_EFFECTS_OVERFLOW_COUNT; i += U32_ONE) {
        FpsFeedbackEvent event = {0};
        event.sequence = (uint64_t)i + U64_ONE;
        event.session = TEST_FPS_EFFECTS_SESSION_ONE;
        event.shot_id = (uint64_t)i + U64_ONE;
        event.kind = FPS_FEEDBACK_SHOT;
        event.weapon = FPS_WEAPON_GLOCK;
        event.origin = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
        event.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_EFFECTS_END_Z);
        TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));
    }
    TEST_CHECK_TRUE(ctx, effects.overflow_count > U32_ZERO);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, FPS_EFFECTS_MAX_TRACERS);
}

static void test_update(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event = {0};
    event.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event.kind = FPS_FEEDBACK_SHOT;
    event.weapon = FPS_WEAPON_P90;
    event.origin = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    event.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_EFFECTS_END_Z);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, TEST_FPS_EFFECTS_DELTA));
    TEST_CHECK_TRUE(ctx, effects.tracers[INDEX_FIRST].lifetime > FPS_F32_ZERO);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, TEST_FPS_EFFECTS_LONG_DELTA));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, effects.active_flash_count, U32_ZERO);
}

static void test_session(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event1 = {0};
    event1.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event1.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event1.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event1.kind = FPS_FEEDBACK_SHOT;
    event1.weapon = FPS_WEAPON_AK47;
    event1.origin = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    event1.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_EFFECTS_END_Z);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event1));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ONE);
    FpsFeedbackEvent event2 = {0};
    event2.sequence = TEST_FPS_EFFECTS_SEQ_TWO;
    event2.session = TEST_FPS_EFFECTS_SESSION_TWO;
    event2.shot_id = TEST_FPS_EFFECTS_SHOT_ID_B;
    event2.kind = FPS_FEEDBACK_IMPACT;
    event2.material = FPS_MATERIAL_METAL;
    event2.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event2));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, effects.active_particle_count, FPS_EFFECTS_PARTICLES_PER_IMPACT);
}

static void test_config_load(TestCaseContext *ctx)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(ctx, test_fps_gpu_fixture_init(&fixture, ctx->allocator));
    StringView cfg_content = string_view_from_cstr(TEST_FPS_EFFECTS_CONFIG_SAMPLE);
    TEST_CHECK_OK(ctx, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_EFFECTS_CONFIG_URI),
        (ByteSpan){(const uint8_t *)cfg_content.bytes, cfg_content.length_bytes}));

    FpsMuzzleEffectsConfig cfg = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_config_load(ctx->allocator, &fixture.vfs, &cfg));
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.tracer_speed, 200.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.tracer_lifetime, 0.2f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.tracer_thickness, 0.03f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.flash_duration, 0.05f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.flash_scale, 0.15f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.particle_lifetime, 0.4f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cfg.particle_gravity, 9.8f, MATH_EPSILON_F32);

    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_extract(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent event = {0};
    event.sequence = TEST_FPS_EFFECTS_SEQ_ONE;
    event.session = TEST_FPS_EFFECTS_SESSION_ONE;
    event.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
    event.kind = FPS_FEEDBACK_SHOT;
    event.weapon = FPS_WEAPON_AK47;
    event.origin = vec3_create(TEST_FPS_EFFECTS_ORIGIN_X, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_ORIGIN_Z);
    event.position = vec3_create(TEST_FPS_EFFECTS_ORIGIN_X, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_END_Z);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &event));

    TracerLineInstance tracers[U32_TWO];
    BillboardCubeInstance flashes[U32_TWO];
    BillboardCubeInstance particles[U32_TWO];
    TracerPassInstances insts = {0};
    FpsMuzzleEffectsExtractParam param = {
        tracers, U32_TWO,
        flashes, U32_TWO,
        particles, U32_TWO
    };
    TEST_CHECK_OK(ctx, fps_muzzle_effects_extract_instances(&effects, &insts, &param));
    TEST_CHECK_U64_EQ(ctx, (uint64_t)insts.tracer_count, (uint64_t)U32_ONE);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)insts.flash_count, (uint64_t)U32_ONE);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)insts.particle_count, (uint64_t)U32_ZERO);
}

static void test_shotgun(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    Vec3 muzzle = vec3_create(TEST_FPS_EFFECTS_ORIGIN_X, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_ORIGIN_Z);
    for (uint32_t p = U32_ZERO; p < TEST_FPS_EFFECTS_PELLET_COUNT; p += U32_ONE) {
        FpsFeedbackEvent ev = {0};
        ev.sequence = (uint64_t)(p + U32_ONE);
        ev.session = TEST_FPS_EFFECTS_SESSION_ONE;
        ev.shot_id = TEST_FPS_EFFECTS_SHOT_ID_A;
        ev.kind = FPS_FEEDBACK_SHOT;
        ev.weapon = FPS_WEAPON_SHOTGUN;
        ev.origin = muzzle;
        ev.position = vec3_create((float)p, TEST_FPS_EFFECTS_ORIGIN_Y, TEST_FPS_EFFECTS_END_Z);
        TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &ev));
    }
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_flash_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, TEST_FPS_EFFECTS_PELLET_COUNT);
    for (uint32_t p = U32_ZERO; p < TEST_FPS_EFFECTS_PELLET_COUNT; p += U32_ONE) {
        TEST_CHECK_TRUE(ctx, effects.tracers[p].is_active);
        TEST_CHECK_FLOAT_NEAR(ctx, effects.tracers[p].end_point.x, (float)p, MATH_EPSILON_F32);
    }
}

static void test_sync_muzzle(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent ev = {
        .sequence = TEST_FPS_EFFECTS_SEQ_ONE, .session = TEST_FPS_EFFECTS_SESSION_ONE,
        .shot_id = TEST_FPS_EFFECTS_SHOT_ID_A, .kind = FPS_FEEDBACK_SHOT,
        .weapon = FPS_WEAPON_AK47, .origin = vec3_create(0.1f, 1.4f, 0.5f),
        .position = vec3_create(0.1f, 1.4f, 10.0f)
    };
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &ev));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_flash_count, U32_ONE);
    Vec3 moved = vec3_create(0.2f, 1.35f, 0.45f);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_sync_muzzle(&effects, moved));
    TEST_CHECK_FLOAT_NEAR(ctx, effects.flashes[INDEX_FIRST].position.x, 0.2f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, effects.flashes[INDEX_FIRST].position.y, 1.35f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, effects.flashes[INDEX_FIRST].position.z, 0.45f, MATH_EPSILON_F32);
}

static void test_reconsume(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_OK(ctx, fps_muzzle_effects_init(&effects, NULL));
    FpsFeedbackEvent ev = {
        .sequence = TEST_FPS_EFFECTS_SEQ_ONE, .session = TEST_FPS_EFFECTS_SESSION_ONE,
        .shot_id = TEST_FPS_EFFECTS_SHOT_ID_A, .kind = FPS_FEEDBACK_SHOT,
        .weapon = FPS_WEAPON_AK47, .origin = vec3_create(0.0f, 0.0f, 0.0f),
        .position = vec3_create(0.0f, 0.0f, 10.0f)
    };
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &ev));
    TEST_CHECK_OK(ctx, fps_muzzle_effects_update(&effects, FPS_F32_ZERO));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ONE);
    TEST_CHECK_OK(ctx, fps_muzzle_effects_consume_event(&effects, &ev));
    TEST_CHECK_U32_EQ(ctx, effects.active_tracer_count, U32_ONE);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsMuzzleEffects effects = {0};
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_init(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_reset(NULL, U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_consume_event(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_consume_event(&effects, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_update(NULL, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_sync_muzzle(NULL, vec3_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_config_load(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_muzzle_effects_extract_instances(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_muzzle_effects_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_MUZZLE_CASE_SHOT, test_shot},
        {TEST_FPS_MUZZLE_CASE_KNIFE, test_knife},
        {TEST_FPS_MUZZLE_CASE_IMPACT, test_impact},
        {TEST_FPS_MUZZLE_CASE_OVERFLOW, test_overflow},
        {TEST_FPS_MUZZLE_CASE_UPDATE, test_update},
        {TEST_FPS_MUZZLE_CASE_SESSION, test_session},
        {TEST_FPS_MUZZLE_CASE_CONFIG, test_config_load},
        {TEST_FPS_MUZZLE_CASE_EXTRACT, test_extract},
        {TEST_FPS_MUZZLE_CASE_SHOTGUN, test_shotgun},
        {TEST_FPS_MUZZLE_CASE_SYNC, test_sync_muzzle},
        {TEST_FPS_MUZZLE_CASE_RECONSUME, test_reconsume},
        {TEST_FPS_MUZZLE_CASE_INVALID, test_invalid}
    };
    TestSuiteDesc suite = {TEST_FPS_MUZZLE_EFFECTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
