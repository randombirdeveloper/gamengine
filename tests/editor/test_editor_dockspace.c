#include "editor/test_editor_dockspace.h"
#include <string.h>
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_dockspace.h"
#include "editor/test_editor_dockspace_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_dockspace_init_and_register(TestCaseContext *ctx)
{
    EditorDockspace dock;

    TEST_CHECK_OK(ctx, editor_dockspace_init(&dock, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, dock.panel_count, EDITOR_U32_ZERO);

    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, TEST_DOCK_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT));
    TEST_CHECK_U32_EQ(ctx, dock.panel_count, EDITOR_U32_ONE);

    TEST_CHECK_RESULT(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, TEST_DOCK_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT), ENGINE_RESULT_ERR_ALREADY_EXISTS);

    const EditorDockPanel *panel = NULL;
    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, &panel));
    TEST_CHECK_NOT_NULL(ctx, panel);
    TEST_CHECK_U32_EQ(ctx, panel->id, TEST_DOCK_PANEL_ID_HIERARCHY);
    TEST_CHECK_TRUE(ctx, panel->is_open);

    TEST_CHECK_RESULT(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_UNKNOWN, &panel), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&dock));
}

static void test_editor_dockspace_layout_calculation(TestCaseContext *ctx)
{
    EditorDockspace dock;

    TEST_CHECK_OK(ctx, editor_dockspace_init(&dock, ctx->allocator));

    UiRect bounds;
    bounds.x = TEST_DOCK_CONTAINER_X;
    bounds.y = TEST_DOCK_CONTAINER_Y;
    bounds.width = TEST_DOCK_CONTAINER_W;
    bounds.height = TEST_DOCK_CONTAINER_H;

    TEST_CHECK_OK(ctx, editor_dockspace_set_container_bounds(&dock, bounds));
    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, TEST_DOCK_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT));
    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_INSPECTOR, TEST_DOCK_NAME_INSPECTOR, EDITOR_DOCK_SLOT_RIGHT));
    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_VIEWPORT, TEST_DOCK_NAME_VIEWPORT, EDITOR_DOCK_SLOT_CENTER));
    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_CONSOLE, TEST_DOCK_NAME_CONSOLE, EDITOR_DOCK_SLOT_BOTTOM));

    const EditorDockPanel *left_panel = NULL;
    const EditorDockPanel *right_panel = NULL;
    const EditorDockPanel *center_panel = NULL;
    const EditorDockPanel *bottom_panel = NULL;

    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, &left_panel));
    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_INSPECTOR, &right_panel));
    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_VIEWPORT, &center_panel));
    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_CONSOLE, &bottom_panel));

    float expected_left_w = TEST_DOCK_CONTAINER_W * EDITOR_DEFAULT_LEFT_RATIO;
    float expected_right_w = TEST_DOCK_CONTAINER_W * EDITOR_DEFAULT_RIGHT_RATIO;
    float expected_top_h = TEST_DOCK_CONTAINER_H * (EDITOR_F32_ONE - EDITOR_DEFAULT_BOTTOM_RATIO);
    float expected_bottom_h = TEST_DOCK_CONTAINER_H * EDITOR_DEFAULT_BOTTOM_RATIO;

    TEST_CHECK_FLOAT_NEAR(ctx, left_panel->bounds.width, expected_left_w, TEST_DOCK_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, left_panel->bounds.height, expected_top_h, TEST_DOCK_TOLERANCE);

    TEST_CHECK_FLOAT_NEAR(ctx, right_panel->bounds.width, expected_right_w, TEST_DOCK_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, right_panel->bounds.height, expected_top_h, TEST_DOCK_TOLERANCE);

    TEST_CHECK_FLOAT_NEAR(ctx, bottom_panel->bounds.width, TEST_DOCK_CONTAINER_W, TEST_DOCK_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, bottom_panel->bounds.height, expected_bottom_h, TEST_DOCK_TOLERANCE);

    TEST_CHECK_FLOAT_NEAR(ctx, center_panel->bounds.x, expected_left_w, TEST_DOCK_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, center_panel->bounds.height, expected_top_h, TEST_DOCK_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&dock));
}

static void test_editor_dockspace_panel_toggle(TestCaseContext *ctx)
{
    EditorDockspace dock;

    TEST_CHECK_OK(ctx, editor_dockspace_init(&dock, ctx->allocator));
    TEST_CHECK_OK(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, TEST_DOCK_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT));

    TEST_CHECK_OK(ctx, editor_dockspace_set_panel_open(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, false));
    const EditorDockPanel *panel = NULL;
    TEST_CHECK_OK(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, &panel));
    TEST_CHECK_FALSE(ctx, panel->is_open);
    TEST_CHECK_FLOAT_NEAR(ctx, panel->bounds.width, EDITOR_F32_ZERO, TEST_DOCK_TOLERANCE);

    TEST_CHECK_RESULT(ctx, editor_dockspace_set_panel_open(&dock, TEST_DOCK_PANEL_ID_UNKNOWN, true), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&dock));
}

static void test_editor_dockspace_invalid_arguments(TestCaseContext *ctx)
{
    EditorDockspace dock;
    const EditorDockPanel *panel = NULL;
    UiRect bounds;
    memset(&bounds, (int)EDITOR_U32_ZERO, sizeof(UiRect));

    TEST_CHECK_RESULT(ctx, editor_dockspace_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_init(&dock, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_register_panel(NULL, TEST_DOCK_PANEL_ID_HIERARCHY, TEST_DOCK_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_register_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, NULL, EDITOR_DOCK_SLOT_LEFT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_set_container_bounds(NULL, bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_set_split_ratios(NULL, EDITOR_F32_HALF, EDITOR_F32_HALF, EDITOR_F32_HALF), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_recalculate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_set_panel_open(NULL, TEST_DOCK_PANEL_ID_HIERARCHY, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_get_panel(NULL, TEST_DOCK_PANEL_ID_HIERARCHY, &panel), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_dockspace_get_panel(&dock, TEST_DOCK_PANEL_ID_HIERARCHY, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_dockspace_init(&dock, ctx->allocator));
    TEST_CHECK_RESULT(ctx, editor_dockspace_set_split_ratios(&dock, EDITOR_F32_ONE, EDITOR_F32_ONE, EDITOR_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&dock));
}

static const TestCaseDesc k_editor_dockspace_cases[] = {
    {TEST_CASE_EDITOR_DOCK_INIT, test_editor_dockspace_init_and_register},
    {TEST_CASE_EDITOR_DOCK_CALC, test_editor_dockspace_layout_calculation},
    {TEST_CASE_EDITOR_DOCK_TOGGLE, test_editor_dockspace_panel_toggle},
    {TEST_CASE_EDITOR_DOCK_INVALID, test_editor_dockspace_invalid_arguments}
};

void test_editor_dockspace_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_DOCKSPACE_SUITE_NAME;
    suite.cases = k_editor_dockspace_cases;
    suite.case_count = sizeof(k_editor_dockspace_cases) / sizeof(k_editor_dockspace_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
