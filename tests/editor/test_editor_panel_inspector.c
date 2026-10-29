#include "editor/test_editor_panel_inspector.h"
#include <string.h>
#include "containers/handle.h"
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_panel_inspector.h"
#include "editor/test_editor_panel_inspector_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_panel_inspector_init_and_target(TestCaseContext *ctx)
{
    EditorPanelInspector inspector;

    TEST_CHECK_OK(ctx, editor_panel_inspector_init(&inspector, ctx->allocator));
    TEST_CHECK_FALSE(ctx, inspector.has_target);
    TEST_CHECK_U32_EQ(ctx, inspector.component_count, EDITOR_U32_ZERO);

    Handle target = resource_handle_make(TEST_INSPECT_TARGET_SLOT, TEST_INSPECT_GEN_ONE, TEST_INSPECT_TYPE_ENTITY);
    TEST_CHECK_OK(ctx, editor_panel_inspector_set_target(&inspector, target));
    TEST_CHECK_TRUE(ctx, inspector.has_target);
    TEST_CHECK_TRUE(ctx, resource_handle_equals(inspector.target_entity, target));

    TEST_CHECK_OK(ctx, editor_panel_inspector_clear_target(&inspector));
    TEST_CHECK_FALSE(ctx, inspector.has_target);

    TEST_CHECK_OK(ctx, editor_panel_inspector_cleanup(&inspector));
}

static void test_editor_panel_inspector_fields(TestCaseContext *ctx)
{
    EditorPanelInspector inspector;

    TEST_CHECK_OK(ctx, editor_panel_inspector_init(&inspector, ctx->allocator));

    TEST_CHECK_OK(ctx, editor_panel_inspector_register_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_NAME_TRANSFORM));
    TEST_CHECK_U32_EQ(ctx, inspector.component_count, EDITOR_U32_ONE);

    TEST_CHECK_RESULT(ctx, editor_panel_inspector_register_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_NAME_TRANSFORM), ENGINE_RESULT_ERR_ALREADY_EXISTS);

    TEST_CHECK_OK(ctx, editor_panel_inspector_add_field(&inspector, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_FIELD_POS, EDITOR_FIELD_TYPE_VEC3, TEST_INSPECT_OFFSET_ZERO, TEST_INSPECT_MIN_VAL, TEST_INSPECT_MAX_VAL));
    TEST_CHECK_OK(ctx, editor_panel_inspector_add_field(&inspector, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_FIELD_ROT, EDITOR_FIELD_TYPE_VEC3, TEST_INSPECT_OFFSET_TWELVE, TEST_INSPECT_MIN_VAL, TEST_INSPECT_MAX_VAL));

    TEST_CHECK_RESULT(ctx, editor_panel_inspector_add_field(&inspector, TEST_INSPECT_COMP_UNKNOWN, TEST_INSPECT_FIELD_POS, EDITOR_FIELD_TYPE_VEC3, TEST_INSPECT_OFFSET_ZERO, TEST_INSPECT_MIN_VAL, TEST_INSPECT_MAX_VAL), ENGINE_RESULT_ERR_NOT_FOUND);

    const EditorInspectorComponent *comp = NULL;
    TEST_CHECK_OK(ctx, editor_panel_inspector_get_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, &comp));
    TEST_CHECK_NOT_NULL(ctx, comp);
    TEST_CHECK_U32_EQ(ctx, comp->field_count, EDITOR_U32_TWO);
    TEST_CHECK_CSTR_EQ(ctx, comp->fields[EDITOR_U32_ZERO].name, TEST_INSPECT_FIELD_POS);
    TEST_CHECK_TRUE(ctx, comp->fields[EDITOR_U32_ZERO].type == EDITOR_FIELD_TYPE_VEC3);

    TEST_CHECK_OK(ctx, editor_panel_inspector_cleanup(&inspector));
}

static void test_editor_panel_inspector_expand(TestCaseContext *ctx)
{
    EditorPanelInspector inspector;

    TEST_CHECK_OK(ctx, editor_panel_inspector_init(&inspector, ctx->allocator));
    TEST_CHECK_OK(ctx, editor_panel_inspector_register_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_NAME_TRANSFORM));

    const EditorInspectorComponent *comp = NULL;
    TEST_CHECK_OK(ctx, editor_panel_inspector_get_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, &comp));
    TEST_CHECK_TRUE(ctx, comp->is_expanded);

    TEST_CHECK_OK(ctx, editor_panel_inspector_toggle_expanded(&inspector, TEST_INSPECT_COMP_TRANSFORM));
    TEST_CHECK_FALSE(ctx, comp->is_expanded);

    TEST_CHECK_OK(ctx, editor_panel_inspector_toggle_expanded(&inspector, TEST_INSPECT_COMP_TRANSFORM));
    TEST_CHECK_TRUE(ctx, comp->is_expanded);

    TEST_CHECK_RESULT(ctx, editor_panel_inspector_toggle_expanded(&inspector, TEST_INSPECT_COMP_UNKNOWN), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_panel_inspector_cleanup(&inspector));
}

static void test_editor_panel_inspector_invalid_arguments(TestCaseContext *ctx)
{
    EditorPanelInspector inspector;
    Handle target = resource_handle_make(TEST_INSPECT_TARGET_SLOT, TEST_INSPECT_GEN_ONE, TEST_INSPECT_TYPE_ENTITY);
    const EditorInspectorComponent *comp = NULL;

    TEST_CHECK_RESULT(ctx, editor_panel_inspector_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_init(&inspector, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_set_target(NULL, target), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_clear_target(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_register_component(NULL, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_NAME_TRANSFORM), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_register_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_add_field(NULL, TEST_INSPECT_COMP_TRANSFORM, TEST_INSPECT_FIELD_POS, EDITOR_FIELD_TYPE_VEC3, TEST_INSPECT_OFFSET_ZERO, TEST_INSPECT_MIN_VAL, TEST_INSPECT_MAX_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_add_field(&inspector, TEST_INSPECT_COMP_TRANSFORM, NULL, EDITOR_FIELD_TYPE_VEC3, TEST_INSPECT_OFFSET_ZERO, TEST_INSPECT_MIN_VAL, TEST_INSPECT_MAX_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_toggle_expanded(NULL, TEST_INSPECT_COMP_TRANSFORM), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_get_component(NULL, TEST_INSPECT_COMP_TRANSFORM, &comp), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_inspector_get_component(&inspector, TEST_INSPECT_COMP_TRANSFORM, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_inspector_cases[] = {
    {TEST_CASE_EDITOR_INSPECTOR_INIT, test_editor_panel_inspector_init_and_target},
    {TEST_CASE_EDITOR_INSPECTOR_FIELDS, test_editor_panel_inspector_fields},
    {TEST_CASE_EDITOR_INSPECTOR_EXPAND, test_editor_panel_inspector_expand},
    {TEST_CASE_EDITOR_INSPECTOR_INVALID, test_editor_panel_inspector_invalid_arguments}
};

void test_editor_panel_inspector_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_INSPECTOR_SUITE_NAME;
    suite.cases = k_editor_inspector_cases;
    suite.case_count = sizeof(k_editor_inspector_cases) / sizeof(k_editor_inspector_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
