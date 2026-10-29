#include "renderer/passes_3d/test_light_3d_component.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/passes_3d/light_3d_component.h"
#include "renderer/passes_3d/test_light_3d_component_defs.h"

static void test_light_3d_comp_nominal_and_values(TestCaseContext *ctx)
{
    Light3DComponent comp = {0};
    TEST_CHECK_OK(ctx, light_3d_component_init(&comp, LIGHT_3D_TYPE_DIRECTIONAL));
    TEST_CHECK_U32_EQ(ctx, comp.type, LIGHT_3D_TYPE_DIRECTIONAL);

    Vec3 clr = vec3_create(TEST_LIGHT_COLOR_R, TEST_LIGHT_COLOR_G, TEST_LIGHT_COLOR_B);
    TEST_CHECK_OK(ctx, light_3d_component_set_color(&comp, clr, TEST_LIGHT_INTENSITY));
    TEST_CHECK_FLOAT_NEAR(ctx, comp.color.x, TEST_LIGHT_COLOR_R, TEST_LIGHT_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.intensity, TEST_LIGHT_INTENSITY, TEST_LIGHT_EPSILON);

    TEST_CHECK_OK(ctx, light_3d_component_set_range(&comp, TEST_LIGHT_RANGE));
    TEST_CHECK_FLOAT_NEAR(ctx, comp.range, TEST_LIGHT_RANGE, TEST_LIGHT_EPSILON);

    TEST_CHECK_OK(ctx, light_3d_component_set_spot_angles(&comp, TEST_LIGHT_INNER, TEST_LIGHT_OUTER));
    TEST_CHECK_FLOAT_NEAR(ctx, comp.inner_cone_angle, TEST_LIGHT_INNER, TEST_LIGHT_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.outer_cone_angle, TEST_LIGHT_OUTER, TEST_LIGHT_EPSILON);

    TEST_CHECK_OK(ctx, light_3d_component_set_shadows(&comp, true, TEST_LIGHT_BIAS, TEST_LIGHT_RES));
    TEST_CHECK_TRUE(ctx, comp.cast_shadows);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.shadow_bias, TEST_LIGHT_BIAS, TEST_LIGHT_EPSILON);
    TEST_CHECK_U32_EQ(ctx, comp.shadow_map_resolution, TEST_LIGHT_RES);
}

static void test_light_3d_comp_guards_and_reflection(TestCaseContext *ctx)
{
    Light3DComponent comp = {0};
    Vec3 clr = vec3_create(TEST_LIGHT_COLOR_R, TEST_LIGHT_COLOR_G, TEST_LIGHT_COLOR_B);

    TEST_CHECK_RESULT(ctx, light_3d_component_init(NULL, LIGHT_3D_TYPE_DIRECTIONAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_init(&comp, TEST_BAD_LIGHT_TYPE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, light_3d_component_set_color(NULL, clr, TEST_LIGHT_INTENSITY), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_set_color(&comp, clr, TEST_BAD_NEG_FLOAT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, light_3d_component_set_range(NULL, TEST_LIGHT_RANGE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_set_range(&comp, TEST_BAD_NEG_FLOAT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, light_3d_component_set_spot_angles(NULL, TEST_LIGHT_INNER, TEST_LIGHT_OUTER), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_set_spot_angles(&comp, TEST_LIGHT_OUTER, TEST_LIGHT_INNER), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, light_3d_component_set_shadows(NULL, true, TEST_LIGHT_BIAS, TEST_LIGHT_RES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_set_shadows(&comp, true, TEST_BAD_NEG_FLOAT, TEST_LIGHT_RES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, light_3d_component_set_shadows(&comp, true, TEST_LIGHT_BIAS, PASSES_3D_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    const ComponentReflectionDesc *desc = light_3d_component_get_reflection_desc();
    TEST_CHECK_TRUE(ctx, desc != NULL);
    TEST_CHECK_CSTR_EQ(ctx, desc->component_type_name, COMPONENT_NAME_LIGHT_3D);
    TEST_CHECK_SIZE_EQ(ctx, desc->component_size_bytes, sizeof(Light3DComponent));
}

static const TestCaseDesc LIGHT_3D_COMP_CASES[] = {
    { TEST_LIGHT_3D_COMP_CASE_NOMINAL, test_light_3d_comp_nominal_and_values },
    { TEST_LIGHT_3D_COMP_CASE_GUARDS, test_light_3d_comp_guards_and_reflection }
};

void test_light_3d_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LIGHT_3D_COMP_SUITE_NAME;
    suite.cases = LIGHT_3D_COMP_CASES;
    suite.case_count = sizeof(LIGHT_3D_COMP_CASES) / sizeof(LIGHT_3D_COMP_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
