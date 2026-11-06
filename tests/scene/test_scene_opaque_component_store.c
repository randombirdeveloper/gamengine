#include "scene/test_scene_opaque_component_store.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "scene/scene_opaque_component_store.h"
#include "scene/scene_opaque_component_store_defs.h"
#include "scene/test_scene_opaque_component_store_defs.h"

static void test_add_and_retrieve_entries(TestCaseContext *ctx)
{
    SceneOpaqueComponentStore store = {0};
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&store));
    TEST_CHECK_U32_EQ(ctx, scene_opaque_store_count(&store), SCENE_OPAQUE_COUNT_ZERO);

    size_t json_len = strlen(TEST_SCENE_OPAQUE_JSON);
    TEST_CHECK_OK(ctx, scene_opaque_store_add(&store, TEST_SCENE_OPAQUE_ENTITY_ID,
        TEST_SCENE_OPAQUE_TYPE, TEST_SCENE_OPAQUE_JSON, json_len));
    TEST_CHECK_U32_EQ(ctx, scene_opaque_store_count(&store), SCENE_OPAQUE_COUNT_ONE);

    const SceneOpaqueComponentEntry *entry = scene_opaque_store_get(&store, SCENE_OPAQUE_COUNT_ZERO);
    TEST_CHECK_NOT_NULL(ctx, entry);
    TEST_CHECK_U32_EQ(ctx, entry->entity_local_id, TEST_SCENE_OPAQUE_ENTITY_ID);
    TEST_CHECK_TRUE(ctx, strcmp(entry->type_name, TEST_SCENE_OPAQUE_TYPE) == 0);
    TEST_CHECK_TRUE(ctx, strcmp(entry->json_data, TEST_SCENE_OPAQUE_JSON) == 0);
}

static void test_find_by_entity(TestCaseContext *ctx)
{
    SceneOpaqueComponentStore store = {0};
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&store));

    size_t len = strlen(TEST_SCENE_OPAQUE_JSON);
    TEST_CHECK_OK(ctx, scene_opaque_store_add(&store, 1U, "TypeA", TEST_SCENE_OPAQUE_JSON, len));
    TEST_CHECK_OK(ctx, scene_opaque_store_add(&store, 1U, "TypeB", TEST_SCENE_OPAQUE_JSON, len));
    TEST_CHECK_OK(ctx, scene_opaque_store_add(&store, 2U, "TypeC", TEST_SCENE_OPAQUE_JSON, len));

    const SceneOpaqueComponentEntry *e0 = scene_opaque_store_find_by_entity(&store, 1U, 0U);
    TEST_CHECK_NOT_NULL(ctx, e0);
    TEST_CHECK_TRUE(ctx, strcmp(e0->type_name, "TypeA") == 0);

    const SceneOpaqueComponentEntry *e1 = scene_opaque_store_find_by_entity(&store, 1U, 1U);
    TEST_CHECK_NOT_NULL(ctx, e1);
    TEST_CHECK_TRUE(ctx, strcmp(e1->type_name, "TypeB") == 0);

    const SceneOpaqueComponentEntry *e2 = scene_opaque_store_find_by_entity(&store, 1U, 2U);
    TEST_CHECK_NULL(ctx, e2);
}

static void test_capacity_and_bounds(TestCaseContext *ctx)
{
    SceneOpaqueComponentStore store = {0};
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&store));

    size_t len = strlen(TEST_SCENE_OPAQUE_JSON);
    for (uint32_t i = 0U; i < SCENE_OPAQUE_MAX_ENTRIES; ++i) {
        TEST_CHECK_OK(ctx, scene_opaque_store_add(&store, i, "T", TEST_SCENE_OPAQUE_JSON, len));
    }
    TEST_CHECK_RESULT(ctx, scene_opaque_store_add(&store, 999U, "T", TEST_SCENE_OPAQUE_JSON, len),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_invalid_arguments(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, scene_opaque_store_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_opaque_store_add(NULL, 0U, NULL, NULL, 0U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, scene_opaque_store_count(NULL), 0U);
    TEST_CHECK_NULL(ctx, scene_opaque_store_get(NULL, 0U));
    TEST_CHECK_NULL(ctx, scene_opaque_store_find_by_entity(NULL, 0U, 0U));
}

static const TestCaseDesc k_cases[] = {
    {TEST_SCENE_OPAQUE_STORE_ADD, test_add_and_retrieve_entries},
    {TEST_SCENE_OPAQUE_STORE_FIND, test_find_by_entity},
    {TEST_SCENE_OPAQUE_STORE_CAPACITY, test_capacity_and_bounds},
    {TEST_SCENE_OPAQUE_STORE_INVALID, test_invalid_arguments}
};

void test_scene_opaque_component_store_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SCENE_OPAQUE_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
