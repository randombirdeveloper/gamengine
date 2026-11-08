#include "game/test_fps_interaction_tuning.h"
#include <string.h>
#include <math.h>
#include "game/test_fps_tactical_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_interaction_tuning.h"
#include "game/fps_noise_field_defs.h"
#include "game/fps_gurney_profile.h"
#include "game/fps_hand_interaction.h"
#include "game/fps_magazine_props.h"
#include "game/test_fps_interaction_tuning_defs.h"
#include "vfs/vfs_backend_mock.h"

static EngineResult create_fixture(
    Allocator *allocator, const char *text, VfsContext *out_vfs)
{
    EngineResult status = vfs_context_create(allocator, out_vfs);
    VfsBackendMock *backend = NULL;
    if (engine_result_is_ok(status)) status = vfs_backend_mock_create(allocator, false, &backend);
    if (engine_result_is_ok(status)) {
        status = vfs_context_mount(
            out_vfs, string_view_from_cstr(TEST_FPS_TUNING_SCHEME), I32_ZERO,
            vfs_backend_mock_as_backend(backend), true);
    }
    if (engine_result_is_ok(status)) {
        status = vfs_backend_mock_put_file(
            backend, string_view_from_cstr(TEST_FPS_TUNING_PATH),
            (ByteSpan){(const uint8_t *)text, strlen(text)}, U64_ZERO);
    }
    if (engine_result_is_error(status)) engine_result_ignore(vfs_context_destroy(out_vfs));
    return status;
}

static void test_load(TestCaseContext *context)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(context, create_fixture(context->allocator, TEST_FPS_TUNING_VALID, &vfs));
    FpsInteractionTuning tuning = {0};
    TEST_CHECK_OK(context, fps_interaction_tuning_load(context->allocator, &vfs, &tuning));
    TEST_CHECK_FLOAT_NEAR(context, tuning.magazine.lifetime_seconds, TEST_FPS_TUNING_LIFETIME, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, tuning.hand.reach_seconds, TEST_FPS_TUNING_REACH, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, tuning.gurney.rising_seconds, TEST_FPS_TUNING_RISE, TEST_FPS_TUNING_EPSILON);
    FpsMagazinePool pool = {0};
    FpsHandInteraction hand = {0};
    FpsGurneyInteraction gurney = {0};
    TEST_CHECK_OK(context, fps_magazine_pool_init_with_tuning(
        &pool, &tuning.magazine));
    TEST_CHECK_OK(context, fps_hand_interaction_init_with_tuning(
        &hand, &tuning.hand));
    TEST_CHECK_OK(context, fps_gurney_interaction_init_with_tuning(
        &gurney, &tuning.gurney));
    TEST_CHECK_FLOAT_NEAR(context, pool.tuning.lifetime_seconds,
        TEST_FPS_TUNING_LIFETIME, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, hand.tuning.reach_seconds,
        TEST_FPS_TUNING_REACH, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, gurney.profile.rising_duration,
        TEST_FPS_TUNING_RISE, TEST_FPS_TUNING_EPSILON);
    TEST_CHECK_U32_EQ(context, tuning.tactical.required_shots, FPS_NOISE_REQUIRED_SHOTS);
    tuning.tactical.required_shots = U32_ZERO;
    TEST_CHECK_RESULT(context, fps_interaction_tuning_validate(&tuning), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    tuning.tactical.required_shots = FPS_NOISE_REQUIRED_SHOTS;
    tuning.tactical.shot_interval_seconds = NAN;
    TEST_CHECK_RESULT(context, fps_interaction_tuning_validate(&tuning), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
}

static void test_invalid(TestCaseContext *context)
{
    const char *const inputs[] = {TEST_FPS_TUNING_MISSING, TEST_FPS_TUNING_INVALID};
    for (uint32_t index = U32_ZERO; index < U32_TWO; index += U32_ONE) {
        VfsContext vfs = {0};
        TEST_CHECK_OK(context, create_fixture(context->allocator, inputs[index], &vfs));
        FpsInteractionTuning tuning = {0};
        TEST_CHECK_RESULT(context, fps_interaction_tuning_load(
            context->allocator, &vfs, &tuning), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
        TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    }
}

static void test_guards(TestCaseContext *context)
{
    FpsInteractionTuning tuning = {0};
    TEST_CHECK_RESULT(context, fps_interaction_tuning_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_tuning_validate(&tuning), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_interaction_tuning_load(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static EngineResult oom_operation(Allocator *allocator, void *user_data)
{
    (void)user_data;
    VfsContext vfs = {0};
    EngineResult status = create_fixture(allocator, TEST_FPS_TUNING_VALID, &vfs);
    if (engine_result_is_ok(status)) {
        FpsInteractionTuning tuning = {0};
        status = fps_interaction_tuning_load(allocator, &vfs, &tuning);
    }
    if (vfs.allocator != NULL) engine_result_ignore(vfs_context_destroy(&vfs));
    return status;
}

static void test_oom(TestCaseContext *context)
{
    fixture_memory_run_oom_sweep(
        context, oom_operation, NULL, TEST_FPS_TUNING_OOM_LIMIT);
}

static const TestCaseDesc CASES[] = {
    {TEST_FPS_INTERACTION_TUNING_CASE_LOAD, test_load},
    {TEST_FPS_INTERACTION_TUNING_CASE_INVALID, test_invalid},
    {TEST_FPS_INTERACTION_TUNING_CASE_GUARDS, test_guards},
    {TEST_FPS_INTERACTION_TUNING_CASE_OOM, test_oom}
};

void test_fps_interaction_tuning_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_INTERACTION_TUNING_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
