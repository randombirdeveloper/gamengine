#include "scene/test_scene_json_reader.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "scene/scene_json_reader.h"
#include "scene/test_scene_json_reader_defs.h"

static SceneJsonSlice fixture_object(void)
{
    return (SceneJsonSlice){ TEST_SCENE_JSON_READER_JSON, strlen(TEST_SCENE_JSON_READER_JSON) };
}

static void test_typed_values(TestCaseContext *context)
{
    SceneJsonSlice object = fixture_object();
    uint32_t id = 0U, maximum = 0U;
    float number = 0.0f;
    bool enabled = false;
    TEST_CHECK_OK(context, scene_json_find_u32(object, "Id", 0U, &id));
    TEST_CHECK_OK(context, scene_json_find_u32(object, "Max", 0U, &maximum));
    TEST_CHECK_OK(context, scene_json_find_f32(object, "Float", 0.0f, &number));
    TEST_CHECK_OK(context, scene_json_find_bool(object, "Enabled", false, &enabled));
    TEST_CHECK_U32_EQ(context, id, TEST_SCENE_JSON_READER_EXACT_ID);
    TEST_CHECK_U32_EQ(context, maximum, UINT32_MAX);
    TEST_CHECK_FLOAT_NEAR(context, number, TEST_SCENE_JSON_READER_FLOAT_VALUE, TEST_SCENE_JSON_READER_EPSILON);
    TEST_CHECK_TRUE(context, enabled);
}

static void test_nested_objects(TestCaseContext *context)
{
    SceneJsonSlice object = fixture_object(), children = {0}, child = {0}, name = {0};
    size_t cursor = SIZE_ZERO;
    uint32_t parent_id = 0U, child_id = 0U;
    TEST_CHECK_OK(context, scene_json_find_u32(object, "Id", 0U, &parent_id));
    TEST_CHECK_TRUE(context, scene_json_find_array(object, "Children", &children));
    TEST_CHECK_OK(context, scene_json_next_object(children, &cursor, &child));
    TEST_CHECK_OK(context, scene_json_find_u32(child, "Id", 0U, &child_id));
    TEST_CHECK_TRUE(context, scene_json_find_value(child, "Name", &name));
    TEST_CHECK_U32_EQ(context, parent_id, TEST_SCENE_JSON_READER_EXACT_ID);
    TEST_CHECK_U32_EQ(context, child_id, 9U);
    TEST_CHECK_TRUE(context, scene_json_slice_equals(name, "Child"));
    TEST_CHECK_RESULT(context, scene_json_next_object(children, &cursor, &child), ENGINE_RESULT_ERR_NOT_FOUND);
}

static void test_errors(TestCaseContext *context)
{
    uint32_t integer = 0U;
    bool boolean = false;
    TEST_CHECK_RESULT(context, scene_json_parse_u32((SceneJsonSlice){ TEST_SCENE_JSON_READER_OVERFLOW, strlen(TEST_SCENE_JSON_READER_OVERFLOW) }, &integer), ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(context, scene_json_parse_u32((SceneJsonSlice){ TEST_SCENE_JSON_READER_FRACTION, strlen(TEST_SCENE_JSON_READER_FRACTION) }, &integer), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, scene_json_parse_bool((SceneJsonSlice){ TEST_SCENE_JSON_READER_BAD_BOOL, strlen(TEST_SCENE_JSON_READER_BAD_BOOL) }, &boolean), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, scene_json_next_object((SceneJsonSlice){ TEST_SCENE_JSON_READER_FRACTION, strlen(TEST_SCENE_JSON_READER_FRACTION) }, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_scene_json_reader_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_SCENE_JSON_READER_TYPED, test_typed_values },
        { TEST_SCENE_JSON_READER_NESTED, test_nested_objects },
        { TEST_SCENE_JSON_READER_ERRORS, test_errors }
    };
    TestSuiteDesc suite = { TEST_SCENE_JSON_READER_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
