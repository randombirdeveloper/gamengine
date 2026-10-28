#include "scene/test_property_reflection.h"
#include "scene/test_property_reflection_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "scene/property_reflection.h"

static void test_reflection_registration_and_lookup(TestCaseContext *ctx)
{
    PropertyReflectionRegistry registry = {0};
    EngineResult res = property_reflection_registry_init(&registry, ctx->allocator);
    TEST_CHECK_OK(ctx, res);

    static const PropertyFieldDesc tf_fields[] = {
        { TEST_REFL_FIELD_POS, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { TEST_REFL_FIELD_ROT, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { TEST_REFL_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };

    ComponentReflectionDesc desc = {0};
    desc.component_type_name = SCENE_COMPONENT_TRANSFORM3D_NAME;
    desc.schema_version = TEST_REFL_SCHEMA_VERSION_ONE;
    desc.component_size_bytes = sizeof(Transform3D);
    desc.component_alignment_bytes = _Alignof(Transform3D);
    desc.fields = tf_fields;
    desc.field_count = TEST_REFL_FIELD_COUNT_THREE;

    res = property_reflection_register(&registry, TEST_REFL_TYPE_ID_TEST, &desc);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, property_reflection_get_count(&registry), SCENE_COUNT_ONE);

    const ComponentReflectionDesc *found_by_id = property_reflection_find_by_type_id(
        &registry, TEST_REFL_TYPE_ID_TEST);
    TEST_CHECK_NOT_NULL(ctx, found_by_id);
    TEST_CHECK_U32_EQ(ctx, found_by_id->schema_version, TEST_REFL_SCHEMA_VERSION_ONE);
    TEST_CHECK_SIZE_EQ(ctx, found_by_id->field_count, TEST_REFL_FIELD_COUNT_THREE);

    const ComponentReflectionDesc *found_by_name = property_reflection_find_by_name(
        &registry, SCENE_COMPONENT_TRANSFORM3D_NAME);
    TEST_CHECK_NOT_NULL(ctx, found_by_name);
    TEST_CHECK_SIZE_EQ(ctx, found_by_name->component_size_bytes, sizeof(Transform3D));

    property_reflection_registry_shutdown(&registry);
}

static void test_reflection_null_guards_and_capacity(TestCaseContext *ctx)
{
    PropertyReflectionRegistry registry = {0};
    EngineResult res = property_reflection_registry_init(NULL, ctx->allocator);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = property_reflection_registry_init(&registry, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = property_reflection_registry_init(&registry, ctx->allocator);
    TEST_CHECK_OK(ctx, res);

    res = property_reflection_register(&registry, TEST_REFL_TYPE_ID_TEST, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    const ComponentReflectionDesc *found = property_reflection_find_by_name(NULL, SCENE_COMPONENT_TRANSFORM3D_NAME);
    TEST_CHECK_TRUE(ctx, found == NULL);

    found = property_reflection_find_by_name(&registry, NULL);
    TEST_CHECK_TRUE(ctx, found == NULL);

    property_reflection_registry_shutdown(&registry);
}

static const TestCaseDesc k_refl_cases[] = {
    {TEST_REFL_CASE_LOOKUP, test_reflection_registration_and_lookup},
    {TEST_REFL_CASE_GUARDS, test_reflection_null_guards_and_capacity}
};

void test_property_reflection_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_REFL_SUITE_NAME;
    suite.cases = k_refl_cases;
    suite.case_count = TEST_REFL_CASE_COUNT;
    test_runner_register_suite(runner, &suite);
}
