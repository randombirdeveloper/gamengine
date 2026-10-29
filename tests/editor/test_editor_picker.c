#include "editor/test_editor_picker.h"
#include <string.h>
#include "containers/handle.h"
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_picker.h"
#include "editor/test_editor_picker_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "math/vec3.h"

static void test_editor_picker_init_and_register(TestCaseContext *ctx)
{
    EditorPicker picker;

    TEST_CHECK_OK(ctx, editor_picker_init(&picker));
    TEST_CHECK_U32_EQ(ctx, picker.item_count, EDITOR_U32_ZERO);

    Handle entity = resource_handle_make(TEST_PICKER_SLOT_FIRST, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
    AABB3 box;
    box.min = vec3_create(TEST_PICKER_BOX1_MIN_X, TEST_PICKER_BOX1_MIN_X, TEST_PICKER_BOX1_Z);
    box.max = vec3_create(TEST_PICKER_BOX1_MAX_X, TEST_PICKER_BOX1_MAX_X, TEST_PICKER_BOX1_Z + EDITOR_F32_TWO);

    TEST_CHECK_OK(ctx, editor_picker_register_entity(&picker, entity, box));
    TEST_CHECK_U32_EQ(ctx, picker.item_count, EDITOR_U32_ONE);

    TEST_CHECK_OK(ctx, editor_picker_clear(&picker));
    TEST_CHECK_U32_EQ(ctx, picker.item_count, EDITOR_U32_ZERO);
}

static void test_editor_picker_raycast_closest(TestCaseContext *ctx)
{
    EditorPicker picker;

    TEST_CHECK_OK(ctx, editor_picker_init(&picker));

    Handle h_front = resource_handle_make(TEST_PICKER_SLOT_FIRST, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
    AABB3 box_front;
    box_front.min = vec3_create(TEST_PICKER_BOX1_MIN_X, TEST_PICKER_BOX1_MIN_X, TEST_PICKER_BOX1_Z);
    box_front.max = vec3_create(TEST_PICKER_BOX1_MAX_X, TEST_PICKER_BOX1_MAX_X, TEST_PICKER_BOX1_Z + EDITOR_F32_TWO);
    TEST_CHECK_OK(ctx, editor_picker_register_entity(&picker, h_front, box_front));

    Handle h_back = resource_handle_make(TEST_PICKER_SLOT_SECOND, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
    AABB3 box_back;
    box_back.min = vec3_create(TEST_PICKER_BOX2_MIN_X, TEST_PICKER_BOX2_MIN_X, TEST_PICKER_BOX2_Z);
    box_back.max = vec3_create(TEST_PICKER_BOX2_MAX_X, TEST_PICKER_BOX2_MAX_X, TEST_PICKER_BOX2_Z + EDITOR_F32_TWO);
    TEST_CHECK_OK(ctx, editor_picker_register_entity(&picker, h_back, box_back));

    Ray3 ray_hit = ray3_create(vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, TEST_PICKER_RAY_ORIGIN_Z), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, EDITOR_F32_ONE));
    EditorPickerHit hit;
    memset(&hit, (int)EDITOR_U32_ZERO, sizeof(EditorPickerHit));

    TEST_CHECK_OK(ctx, editor_picker_raycast(&picker, ray_hit, &hit));
    TEST_CHECK_TRUE(ctx, resource_handle_equals(hit.entity, h_front));

    float expected_dist = TEST_PICKER_BOX1_Z - TEST_PICKER_RAY_ORIGIN_Z;
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, expected_dist, TEST_PICKER_TOLERANCE);

    Ray3 ray_miss = ray3_create(vec3_create(TEST_PICKER_RAY_MISS_X, EDITOR_F32_ZERO, TEST_PICKER_RAY_ORIGIN_Z), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, EDITOR_F32_ONE));
    TEST_CHECK_RESULT(ctx, editor_picker_raycast(&picker, ray_miss, &hit), ENGINE_RESULT_ERR_NOT_FOUND);
}

static void test_editor_picker_capacity_limit(TestCaseContext *ctx)
{
    EditorPicker picker;

    TEST_CHECK_OK(ctx, editor_picker_init(&picker));

    for (uint32_t i = EDITOR_U32_ZERO; i < EDITOR_PICKER_MAX_ITEMS; i += EDITOR_U32_ONE) {
        Handle h = resource_handle_make(i, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
        AABB3 b;
        b.min = vec3_zero();
        b.max = vec3_one();
        TEST_CHECK_OK(ctx, editor_picker_register_entity(&picker, h, b));
    }
    TEST_CHECK_U32_EQ(ctx, picker.item_count, EDITOR_PICKER_MAX_ITEMS);

    Handle extra = resource_handle_make(TEST_PICKER_SLOT_THIRD, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
    AABB3 b_extra;
    b_extra.min = vec3_zero();
    b_extra.max = vec3_one();
    TEST_CHECK_RESULT(ctx, editor_picker_register_entity(&picker, extra, b_extra), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_editor_picker_invalid_arguments(TestCaseContext *ctx)
{
    EditorPicker picker;
    Handle h = resource_handle_make(TEST_PICKER_SLOT_FIRST, TEST_PICKER_GEN_ONE, TEST_PICKER_TYPE_ENTITY);
    AABB3 b;
    b.min = vec3_zero();
    b.max = vec3_one();
    Ray3 ray = ray3_create(vec3_zero(), vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, EDITOR_F32_ONE));
    EditorPickerHit hit;

    TEST_CHECK_RESULT(ctx, editor_picker_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_picker_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_picker_register_entity(NULL, h, b), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_picker_raycast(NULL, ray, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_picker_raycast(&picker, ray, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_picker_cases[] = {
    {TEST_CASE_EDITOR_PICKER_INIT, test_editor_picker_init_and_register},
    {TEST_CASE_EDITOR_PICKER_RAYCAST, test_editor_picker_raycast_closest},
    {TEST_CASE_EDITOR_PICKER_CAPACITY, test_editor_picker_capacity_limit},
    {TEST_CASE_EDITOR_PICKER_INVALID, test_editor_picker_invalid_arguments}
};

void test_editor_picker_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_PICKER_SUITE_NAME;
    suite.cases = k_editor_picker_cases;
    suite.case_count = sizeof(k_editor_picker_cases) / sizeof(k_editor_picker_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
