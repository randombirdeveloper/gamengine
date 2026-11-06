#include "game/test_fps_progression.h"
#include <string.h>
#include "game/fps_progression.h"
#include "game/test_fps_progression_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_sections(TestCaseContext *ctx)
{
    FpsProgression prog;
    TEST_CHECK_OK(ctx, fps_progression_init(&prog, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, prog.current_section, FPS_SECTION_ENTRANCE);
    TEST_CHECK_FALSE(ctx, prog.blast_doors_unlocked);

    for (uint32_t s = FPS_SECTION_RECEPTION; s <= FPS_SECTION_EVACUATION; s += 1u) {
        TEST_CHECK_OK(ctx, fps_progression_advance_section(&prog, s));
        TEST_CHECK_U32_EQ(ctx, prog.current_section, s);
    }
    TEST_CHECK_TRUE(ctx, prog.blast_doors_unlocked);
    TEST_CHECK_U32_EQ(ctx, prog.highest_section, FPS_SECTION_EVACUATION);

    TEST_CHECK_OK(ctx, fps_progression_register_checkpoint(&prog, FPS_CHECKPOINT_2_SERVICE));
    TEST_CHECK_U32_EQ(ctx, prog.last_checkpoint_id, FPS_CHECKPOINT_2_SERVICE);

    TEST_CHECK_OK(ctx, fps_progression_cleanup(&prog));
}

static void test_combat_metrics(TestCaseContext *ctx)
{
    FpsProgression prog;
    TEST_CHECK_OK(ctx, fps_progression_init(&prog, ctx->allocator));

    TEST_CHECK_OK(ctx, fps_progression_record_shot(&prog, true));
    TEST_CHECK_OK(ctx, fps_progression_record_shot(&prog, false));
    TEST_CHECK_OK(ctx, fps_progression_record_shot(&prog, true));
    TEST_CHECK_OK(ctx, fps_progression_record_shot(&prog, false));

    TEST_CHECK_OK(ctx, fps_progression_record_damage_taken(&prog, 25.5f));
    TEST_CHECK_OK(ctx, fps_progression_record_resource_used(&prog, true));
    TEST_CHECK_OK(ctx, fps_progression_record_resource_used(&prog, false));

    const FpsMissionSummary *sum = fps_progression_get_summary(&prog);
    TEST_CHECK_TRUE(ctx, sum != NULL);
    TEST_CHECK_U32_EQ(ctx, sum->shots_fired, 4u);
    TEST_CHECK_U32_EQ(ctx, sum->shots_hit, 2u);
    TEST_CHECK_U32_EQ(ctx, sum->health_packs_used, 1u);
    TEST_CHECK_U32_EQ(ctx, sum->throwables_used, 1u);

    TEST_CHECK_OK(ctx, fps_progression_cleanup(&prog));
}

static void test_mission_completion(TestCaseContext *ctx)
{
    FpsProgression prog;
    TEST_CHECK_OK(ctx, fps_progression_init(&prog, ctx->allocator));

    for (uint32_t i = 0u; i < 10u; i += 1u) {
        TEST_CHECK_OK(ctx, fps_progression_record_shot(&prog, (i % 2u) == 0u));
    }

    TEST_CHECK_OK(ctx, fps_progression_complete_mission(&prog, 1200.0f, true));

    const FpsMissionSummary *sum = fps_progression_get_summary(&prog);
    TEST_CHECK_TRUE(ctx, sum != NULL);
    TEST_CHECK_TRUE(ctx, sum->is_victory);
    TEST_CHECK_TRUE(ctx, sum->accuracy_pct >= (50.0f - TEST_FPS_PROG_ACCURACY_EPSILON) &&
                          sum->accuracy_pct <= (50.0f + TEST_FPS_PROG_ACCURACY_EPSILON));

    TEST_CHECK_OK(ctx, fps_progression_cleanup(&prog));
}

static void test_prog_null_guards(TestCaseContext *ctx)
{
    FpsProgression prog;

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_init(NULL, ctx->allocator)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_init(&prog, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_cleanup(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_advance_section(NULL, 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_advance_section(&prog, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_advance_section(&prog, 99u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_register_checkpoint(NULL, 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_register_checkpoint(&prog, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_record_shot(NULL, true)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_record_damage_taken(NULL, 1.0f)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_record_resource_used(NULL, true)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_progression_complete_mission(NULL, 0.0f, true)));
    TEST_CHECK_TRUE(ctx, fps_progression_get_summary(NULL) == NULL);
}

static const TestCaseDesc k_cases[] = {
    {TEST_FPS_PROG_INIT_AND_SECTIONS, test_init_and_sections},
    {TEST_FPS_PROG_COMBAT_METRICS, test_combat_metrics},
    {TEST_FPS_PROG_MISSION_COMPLETION, test_mission_completion},
    {TEST_FPS_PROG_NULL_GUARDS, test_prog_null_guards}
};

void test_fps_progression_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_PROGRESSION_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_FPS_PROG_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
