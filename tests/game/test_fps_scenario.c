#include "game/test_fps_scenario.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_scenario.h"
#include "game/fps_level_settings.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_scenario_defs.h"
#include "math/math_defs.h"
static void install_scenarios(TestCaseContext *context, TestFpsGpuFixture *fixture)
{
    static const char *const configs[] = TEST_FPS_SCENARIO_CONFIGS;
    static const char *const uris[] = FPS_SCENARIO_URIS;
    for (uint32_t index = U32_ZERO; index <= FPS_SCENARIO_LAST_VARIANT - FPS_SCENARIO_FIRST_VARIANT; index += U32_ONE) {
        StringView data = string_view_from_cstr(configs[index]);
        TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(uris[index]),
            (ByteSpan){(const uint8_t *)data.bytes, data.length_bytes}));
    }
}
static void test_scenarios(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    install_scenarios(context, &fixture);
    FpsGame *game = NULL;
    FpsFeedbackStream *stream = NULL;
    FpsFeedbackConfig config = FIXTURE_FPS_FEEDBACK_CONFIG;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &game->level_hospital));
    game->has_level_hospital = true;
    TEST_CHECK_OK(context, fps_feedback_create(context->allocator, &config, &stream));
    for (uint32_t variant = FPS_SCENARIO_FIRST_VARIANT; variant <= FPS_SCENARIO_LAST_VARIANT; variant += U32_ONE) {
        FpsScenario scenario = {0};
        FpsScenarioResult first = {0};
        FpsScenarioResult second = {0};
        TEST_CHECK_OK(context, fps_scenario_load(context->allocator, &fixture.vfs, variant, &scenario));
        TEST_CHECK_OK(context, fps_scenario_run(game, stream, &scenario, &first));
        TEST_CHECK_OK(context, fps_scenario_run(game, stream, &scenario, &second));
        TEST_CHECK_TRUE(context, first.event_hash == second.event_hash);
        TEST_CHECK_U32_EQ(context, first.event_count, second.event_count);
        TEST_CHECK_TRUE(context, first.event_count > U32_ZERO);
        TEST_CHECK_U32_EQ(context, first.snapshot.monsters[INDEX_FIRST].health, second.snapshot.monsters[INDEX_FIRST].health);
        if (variant == FPS_SCENARIO_FIRST_VARIANT + U32_ONE) {
            TEST_CHECK_U32_EQ(context, first.snapshot.monsters[INDEX_FIRST].health, (uint32_t)scenario.target.w);
        } else {
            TEST_CHECK_TRUE(context, first.snapshot.monsters[INDEX_FIRST].health < (uint32_t)scenario.target.w);
        }
        if (variant == FPS_SCENARIO_LAST_VARIANT) {
            TEST_CHECK_FALSE(context, first.snapshot.weapons.slots[FPS_WEAPON_GLOCK].is_reloading);
            TEST_CHECK_U32_EQ(context, first.snapshot.weapons.active_slot, FPS_WEAPON_AK47);
        }
    }
    FpsScenario invalid = {0};
    TEST_CHECK_RESULT(context, fps_scenario_validate(&invalid), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_scenario_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_scenario_load(context->allocator, &fixture.vfs, U32_ZERO, &invalid), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_feedback_destroy(stream));
    TEST_CHECK_OK(context, fps_game_destroy(game));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static EngineResult load_oom(Allocator *allocator, void *user_data)
{
    TestFpsGpuFixture *fixture = user_data;
    FpsScenario scenario = {0};
    return fps_scenario_load(allocator, &fixture->vfs, FPS_SCENARIO_FIRST_VARIANT, &scenario);
}
static void test_oom(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    install_scenarios(context, &fixture);
    fixture_memory_run_oom_sweep(context, load_oom, &fixture, TEST_FPS_SCENARIO_OOM_LIMIT);
    test_fps_gpu_fixture_cleanup(&fixture);
}
void test_fps_scenario_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_SCENARIO_CASE, test_scenarios}, {TEST_FPS_SCENARIO_OOM, test_oom}};
    TestSuiteDesc suite = {TEST_FPS_SCENARIO_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
