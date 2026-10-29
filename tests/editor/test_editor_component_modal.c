#include "editor/test_editor_component_modal.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_component_modal.h"
#include "editor/test_editor_component_modal_defs.h"
#include "framework/test_assertions.h"

static void test_modal_init_and_entries(TestCaseContext *ctx)
{
    EditorComponentModal modal;
    EngineResult res = editor_component_modal_init(&modal);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_component_modal_is_open(&modal));
    TEST_CHECK_TRUE(ctx, modal.entry_count == MODAL_MAX_COMPONENTS);
    TEST_CHECK_TRUE(ctx, editor_component_modal_get_filtered_count(&modal) == MODAL_MAX_COMPONENTS);

    res = editor_component_modal_open(&modal, TEST_MODAL_SPAWN_X, TEST_MODAL_SPAWN_Y);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_component_modal_is_open(&modal));

    res = editor_component_modal_close(&modal);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_component_modal_is_open(&modal));
}

static void test_modal_filter_and_select(TestCaseContext *ctx)
{
    EditorComponentModal modal;
    TEST_CHECK_OK(ctx, editor_component_modal_init(&modal));
    TEST_CHECK_OK(ctx, editor_component_modal_open(&modal, TEST_MODAL_SPAWN_X, TEST_MODAL_SPAWN_Y));

    TEST_CHECK_OK(ctx, editor_component_modal_set_filter(&modal, TEST_MODAL_FILTER_COLLIDER));
    TEST_CHECK_TRUE(ctx, editor_component_modal_get_filtered_count(&modal) == TEST_MODAL_COLLIDER_COUNT);

    const ComponentCatalogEntry *entry = NULL;
    TEST_CHECK_OK(ctx, editor_component_modal_get_selected(&modal, &entry));
    TEST_CHECK_NOT_NULL(ctx, entry);
    TEST_CHECK_TRUE(ctx, entry->type_id == COMP_ID_COLLIDER2D);

    TEST_CHECK_OK(ctx, editor_component_modal_select_next(&modal));
    TEST_CHECK_OK(ctx, editor_component_modal_get_selected(&modal, &entry));
    TEST_CHECK_NOT_NULL(ctx, entry);
    TEST_CHECK_TRUE(ctx, entry->type_id == COMP_ID_COLLIDER3D);

    TEST_CHECK_OK(ctx, editor_component_modal_select_prev(&modal));
    TEST_CHECK_OK(ctx, editor_component_modal_get_selected(&modal, &entry));
    TEST_CHECK_NOT_NULL(ctx, entry);
    TEST_CHECK_TRUE(ctx, entry->type_id == COMP_ID_COLLIDER2D);

    TEST_CHECK_OK(ctx, editor_component_modal_set_filter(&modal, TEST_MODAL_FILTER_LIGHT));
    TEST_CHECK_TRUE(ctx, editor_component_modal_get_filtered_count(&modal) == TEST_MODAL_LIGHT_COUNT);

    TEST_CHECK_OK(ctx, editor_component_modal_set_filter(&modal, TEST_MODAL_FILTER_NONE));
    TEST_CHECK_TRUE(ctx, editor_component_modal_get_filtered_count(&modal) == TEST_MODAL_ZERO_COUNT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_get_selected(&modal, &entry), ENGINE_RESULT_ERR_NOT_FOUND);
}

static void test_modal_confirm_and_close(TestCaseContext *ctx)
{
    EditorComponentModal modal;
    TEST_CHECK_OK(ctx, editor_component_modal_init(&modal));
    TEST_CHECK_OK(ctx, editor_component_modal_open(&modal, TEST_MODAL_SPAWN_X, TEST_MODAL_SPAWN_Y));

    TEST_CHECK_OK(ctx, editor_component_modal_set_filter(&modal, TEST_MODAL_FILTER_LIGHT));
    EditorComponentTypeId confirmed_id = COMP_ID_TRANSFORM3D;
    TEST_CHECK_OK(ctx, editor_component_modal_confirm(&modal, &confirmed_id));
    TEST_CHECK_TRUE(ctx, confirmed_id == COMP_ID_LIGHT2D);
    TEST_CHECK_FALSE(ctx, editor_component_modal_is_open(&modal));
}

static void test_modal_invalid_arguments(TestCaseContext *ctx)
{
    EditorComponentModal modal;
    TEST_CHECK_OK(ctx, editor_component_modal_init(&modal));

    const ComponentCatalogEntry *entry = NULL;
    EditorComponentTypeId confirmed_id = COMP_ID_TRANSFORM3D;

    TEST_CHECK_RESULT(ctx, editor_component_modal_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_open(NULL, TEST_MODAL_SPAWN_X, TEST_MODAL_SPAWN_Y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_close(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_component_modal_is_open(NULL));
    TEST_CHECK_RESULT(ctx, editor_component_modal_set_filter(NULL, TEST_MODAL_FILTER_LIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, editor_component_modal_get_filtered_count(NULL) == TEST_MODAL_ZERO_COUNT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_select_next(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_select_prev(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_get_selected(NULL, &entry), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_get_selected(&modal, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_confirm(NULL, &confirmed_id), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_component_modal_confirm(&modal, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc MODAL_TEST_CASES[] = {
    { TEST_CASE_MODAL_INIT, test_modal_init_and_entries },
    { TEST_CASE_MODAL_FILTER, test_modal_filter_and_select },
    { TEST_CASE_MODAL_CONFIRM, test_modal_confirm_and_close },
    { TEST_CASE_MODAL_INVALID, test_modal_invalid_arguments }
};

void test_editor_component_modal_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_COMPONENT_MODAL_SUITE_NAME;
    suite.cases = MODAL_TEST_CASES;
    suite.case_count = sizeof(MODAL_TEST_CASES) / sizeof(MODAL_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
