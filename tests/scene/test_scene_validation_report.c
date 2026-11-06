#include "scene/test_scene_validation_report.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "scene/scene_validation_report.h"
#include "scene/scene_validation_report_defs.h"
#include "scene/test_scene_validation_report_defs.h"

static void test_initialization_and_defaults(TestCaseContext *ctx)
{
    SceneValidationReport report = {0};
    TEST_CHECK_OK(ctx, scene_validation_report_init(&report));
    TEST_CHECK_U32_EQ(ctx, report.error_count, SCENE_VALIDATION_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, report.warning_count, SCENE_VALIDATION_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, report.unknown_component_count, SCENE_VALIDATION_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, report.missing_parent_count, SCENE_VALIDATION_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, report.entities_processed, SCENE_VALIDATION_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, report.schema_version, SCENE_VALIDATION_SCHEMA_V3);
    TEST_CHECK_TRUE(ctx, scene_validation_report_is_valid(&report));
}

static void test_records_errors_and_warnings(TestCaseContext *ctx)
{
    SceneValidationReport report = {0};
    TEST_CHECK_OK(ctx, scene_validation_report_init(&report));
    scene_validation_report_add_warning(&report);
    TEST_CHECK_U32_EQ(ctx, report.warning_count, SCENE_VALIDATION_COUNT_ONE);
    TEST_CHECK_TRUE(ctx, scene_validation_report_is_valid(&report));

    scene_validation_report_add_unknown_component(&report);
    TEST_CHECK_U32_EQ(ctx, report.unknown_component_count, SCENE_VALIDATION_COUNT_ONE);

    scene_validation_report_add_missing_parent(&report);
    TEST_CHECK_U32_EQ(ctx, report.missing_parent_count, SCENE_VALIDATION_COUNT_ONE);

    scene_validation_report_record_entity(&report);
    TEST_CHECK_U32_EQ(ctx, report.entities_processed, SCENE_VALIDATION_COUNT_ONE);

    scene_validation_report_add_error(&report);
    TEST_CHECK_U32_EQ(ctx, report.error_count, SCENE_VALIDATION_COUNT_ONE);
    TEST_CHECK_FALSE(ctx, scene_validation_report_is_valid(&report));
}

static void test_handles_invalid_arguments(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, scene_validation_report_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, scene_validation_report_is_valid(NULL));
    scene_validation_report_add_error(NULL);
    scene_validation_report_add_warning(NULL);
    scene_validation_report_add_unknown_component(NULL);
    scene_validation_report_add_missing_parent(NULL);
    scene_validation_report_record_entity(NULL);
}

static const TestCaseDesc k_cases[] = {
    {TEST_SCENE_VALIDATION_INIT, test_initialization_and_defaults},
    {TEST_SCENE_VALIDATION_ERRORS, test_records_errors_and_warnings},
    {TEST_SCENE_VALIDATION_INVALID, test_handles_invalid_arguments}
};

void test_scene_validation_report_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SCENE_VALIDATION_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
