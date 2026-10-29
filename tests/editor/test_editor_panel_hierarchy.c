#include "editor/test_editor_panel_hierarchy.h"
#include <string.h>
#include "containers/handle.h"
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_panel_hierarchy.h"
#include "editor/test_editor_panel_hierarchy_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_panel_hierarchy_init_and_add(TestCaseContext *ctx)
{
    EditorPanelHierarchy hierarchy;

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_init(&hierarchy, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, hierarchy.node_count, EDITOR_U32_ZERO);
    TEST_CHECK_FALSE(ctx, hierarchy.has_selection);

    Handle h_root = resource_handle_make(TEST_HIER_ROOT_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    Handle h_none;
    memset(&h_none, (int)EDITOR_U32_ZERO, sizeof(Handle));

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_root, TEST_HIER_NAME_ROOT, h_none, false));
    TEST_CHECK_U32_EQ(ctx, hierarchy.node_count, EDITOR_U32_ONE);

    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_root, TEST_HIER_NAME_ROOT, h_none, false), ENGINE_RESULT_ERR_ALREADY_EXISTS);

    const EditorHierarchyNode *node = NULL;
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_get_node(&hierarchy, h_root, &node));
    TEST_CHECK_NOT_NULL(ctx, node);
    TEST_CHECK_CSTR_EQ(ctx, node->name, TEST_HIER_NAME_ROOT);
    TEST_CHECK_TRUE(ctx, node->is_visible);
    TEST_CHECK_TRUE(ctx, node->is_expanded);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_cleanup(&hierarchy));
}

static void test_editor_panel_hierarchy_tree_parenting(TestCaseContext *ctx)
{
    EditorPanelHierarchy hierarchy;

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_init(&hierarchy, ctx->allocator));

    Handle h_root = resource_handle_make(TEST_HIER_ROOT_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    Handle h_child = resource_handle_make(TEST_HIER_CHILD1_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    Handle h_none;
    memset(&h_none, (int)EDITOR_U32_ZERO, sizeof(Handle));

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_root, TEST_HIER_NAME_ROOT, h_none, false));
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_child, TEST_HIER_NAME_CHILD1, h_root, true));

    const EditorHierarchyNode *root_node = NULL;
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_get_node(&hierarchy, h_root, &root_node));
    TEST_CHECK_U32_EQ(ctx, root_node->child_count, EDITOR_U32_ONE);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_set_expanded(&hierarchy, h_root, false));
    TEST_CHECK_FALSE(ctx, root_node->is_expanded);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_set_visibility(&hierarchy, h_child, false));
    const EditorHierarchyNode *child_node = NULL;
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_get_node(&hierarchy, h_child, &child_node));
    TEST_CHECK_FALSE(ctx, child_node->is_visible);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_set_filter(&hierarchy, TEST_HIER_FILTER_PLAYER));
    TEST_CHECK_CSTR_EQ(ctx, hierarchy.filter, TEST_HIER_FILTER_PLAYER);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_cleanup(&hierarchy));
}

static void test_editor_panel_hierarchy_remove_and_select(TestCaseContext *ctx)
{
    EditorPanelHierarchy hierarchy;

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_init(&hierarchy, ctx->allocator));

    Handle h_root = resource_handle_make(TEST_HIER_ROOT_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    Handle h_child = resource_handle_make(TEST_HIER_CHILD1_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    Handle h_none;
    memset(&h_none, (int)EDITOR_U32_ZERO, sizeof(Handle));

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_root, TEST_HIER_NAME_ROOT, h_none, false));
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_add_node(&hierarchy, h_child, TEST_HIER_NAME_CHILD1, h_root, true));

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_select(&hierarchy, h_child));
    TEST_CHECK_TRUE(ctx, hierarchy.has_selection);
    TEST_CHECK_TRUE(ctx, resource_handle_equals(hierarchy.selected_entity, h_child));

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_remove_node(&hierarchy, h_child));
    TEST_CHECK_U32_EQ(ctx, hierarchy.node_count, EDITOR_U32_ONE);
    TEST_CHECK_FALSE(ctx, hierarchy.has_selection);

    const EditorHierarchyNode *root_node = NULL;
    TEST_CHECK_OK(ctx, editor_panel_hierarchy_get_node(&hierarchy, h_root, &root_node));
    TEST_CHECK_U32_EQ(ctx, root_node->child_count, EDITOR_U32_ZERO);

    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_remove_node(&hierarchy, h_child), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, editor_panel_hierarchy_cleanup(&hierarchy));
}

static void test_editor_panel_hierarchy_invalid_arguments(TestCaseContext *ctx)
{
    EditorPanelHierarchy hierarchy;
    Handle h = resource_handle_make(TEST_HIER_ROOT_SLOT, TEST_HIER_GEN_ONE, TEST_HIER_TYPE_ENTITY);
    const EditorHierarchyNode *node = NULL;

    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_init(&hierarchy, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_add_node(NULL, h, TEST_HIER_NAME_ROOT, h, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_add_node(&hierarchy, h, NULL, h, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_remove_node(NULL, h), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_select(NULL, h), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_clear_selection(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_set_expanded(NULL, h, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_set_visibility(NULL, h, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_set_filter(NULL, TEST_HIER_FILTER_PLAYER), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_set_filter(&hierarchy, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_get_node(NULL, h, &node), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_panel_hierarchy_get_node(&hierarchy, h, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_hierarchy_cases[] = {
    {TEST_CASE_EDITOR_HIERARCHY_INIT, test_editor_panel_hierarchy_init_and_add},
    {TEST_CASE_EDITOR_HIERARCHY_TREE, test_editor_panel_hierarchy_tree_parenting},
    {TEST_CASE_EDITOR_HIERARCHY_REMOVE, test_editor_panel_hierarchy_remove_and_select},
    {TEST_CASE_EDITOR_HIERARCHY_INVALID, test_editor_panel_hierarchy_invalid_arguments}
};

void test_editor_panel_hierarchy_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_HIERARCHY_SUITE_NAME;
    suite.cases = k_editor_hierarchy_cases;
    suite.case_count = sizeof(k_editor_hierarchy_cases) / sizeof(k_editor_hierarchy_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
