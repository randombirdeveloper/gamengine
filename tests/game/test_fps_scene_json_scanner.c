#include "game/test_fps_scene_json_scanner.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_scene_json_scanner.h"
#include "game/test_fps_scene_json_scanner_defs.h"

static void test_scanner_parse_float(TestCaseContext *context)
{
    TEST_CHECK_FLOAT_NEAR(context, fps_scene_json_parse_float(TEST_SCAN_FLOAT_SCI_1, strlen(TEST_SCAN_FLOAT_SCI_1)), TEST_SCAN_FLOAT_SCI_1_VAL, TEST_SCAN_FLOAT_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, fps_scene_json_parse_float(TEST_SCAN_FLOAT_SCI_2, strlen(TEST_SCAN_FLOAT_SCI_2)), TEST_SCAN_FLOAT_SCI_2_VAL, TEST_SCAN_FLOAT_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, fps_scene_json_parse_float(TEST_SCAN_FLOAT_SCI_3, strlen(TEST_SCAN_FLOAT_SCI_3)), TEST_SCAN_FLOAT_SCI_3_VAL, TEST_SCAN_FLOAT_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, fps_scene_json_parse_float(TEST_SCAN_FLOAT_NORMAL, strlen(TEST_SCAN_FLOAT_NORMAL)), TEST_SCAN_FLOAT_NORMAL_VAL, TEST_SCAN_FLOAT_EPSILON);
}

static void test_scanner_find_key_escaped_and_children(TestCaseContext *context)
{
    size_t s = SIZE_ZERO, l = SIZE_ZERO;
    const char *j_esc = TEST_SCAN_JSON_ESCAPED;
    size_t esc_len = strlen(j_esc);
    TEST_CHECK_TRUE(context, fps_scene_json_find_key(j_esc, esc_len, "Desc", &s, &l));
    TEST_CHECK_TRUE(context, fps_scene_json_find_key(j_esc, esc_len, "Value", &s, &l));

    const char *j_child = TEST_SCAN_JSON_CHILDREN;
    size_t child_len = strlen(j_child);
    size_t own = fps_scene_json_entity_own_len(j_child, child_len);
    TEST_CHECK_TRUE(context, own < child_len);
    float parent_scale = fps_scene_json_find_f32(j_child, own, "ScaleX", FPS_F32_ONE);
    TEST_CHECK_FLOAT_NEAR(context, parent_scale, TEST_SCAN_VAL_PARENT, TEST_SCAN_FLOAT_EPSILON);
}

void test_fps_scene_json_scanner_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_JSON_SCANNER_CASE_FLOAT, test_scanner_parse_float },
        { TEST_FPS_SCENE_JSON_SCANNER_CASE_KEYS, test_scanner_find_key_escaped_and_children }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_JSON_SCANNER_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
