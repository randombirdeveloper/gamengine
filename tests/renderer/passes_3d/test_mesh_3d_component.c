#include "renderer/passes_3d/test_mesh_3d_component.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/passes_3d/mesh_3d_component.h"
#include "renderer/passes_3d/test_mesh_3d_component_defs.h"

static void test_mesh_3d_comp_nominal_and_bounds(TestCaseContext *ctx)
{
    StaticMesh3DComponent comp = {0};
    TEST_CHECK_OK(ctx, mesh_3d_component_init(&comp));
    TEST_CHECK_TRUE(ctx, comp.cast_shadows);
    TEST_CHECK_TRUE(ctx, comp.receive_shadows);
    TEST_CHECK_TRUE(ctx, comp.visible);

    TEST_CHECK_OK(ctx, mesh_3d_component_set_mesh(&comp, TEST_MESH_ID_VAL));
    TEST_CHECK_U32_EQ(ctx, comp.mesh_asset_id, TEST_MESH_ID_VAL);

    TEST_CHECK_OK(ctx, mesh_3d_component_set_material(&comp, TEST_SLOT_ZERO, TEST_MAT_ID_VAL));
    TEST_CHECK_U32_EQ(ctx, comp.material_asset_ids[TEST_SLOT_ZERO], TEST_MAT_ID_VAL);
    TEST_CHECK_U32_EQ(ctx, comp.material_count, PASSES_3D_U32_ONE);

    Transform3D trans = transform3d_identity();

    Vec3 min_pt = vec3_create(TEST_BOUND_MIN, TEST_BOUND_MIN, TEST_BOUND_MIN);
    Vec3 max_pt = vec3_create(TEST_BOUND_MAX, TEST_BOUND_MAX, TEST_BOUND_MAX);
    AABB3 local_box = aabb3_create(min_pt, max_pt);

    TEST_CHECK_OK(ctx, mesh_3d_component_update_bounds(&comp, &trans, &local_box));
    TEST_CHECK_FLOAT_NEAR(ctx, comp.cached_world_bounds.min.x, TEST_BOUND_MIN, TEST_COMP_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.cached_world_bounds.max.x, TEST_BOUND_MAX, TEST_COMP_EPSILON);

    SkyboxComponent sky = {0};
    TEST_CHECK_OK(ctx, skybox_component_init(&sky));
    TEST_CHECK_TRUE(ctx, sky.enabled);
    TEST_CHECK_FLOAT_NEAR(ctx, sky.exposure, PASSES_3D_DEFAULT_EXPOSURE, TEST_COMP_EPSILON);
}

static void test_mesh_3d_comp_guards_and_reflection(TestCaseContext *ctx)
{
    StaticMesh3DComponent comp = {0};
    Transform3D trans = transform3d_identity();
    AABB3 box = {0};

    TEST_CHECK_RESULT(ctx, mesh_3d_component_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_set_mesh(NULL, TEST_MESH_ID_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_set_material(NULL, TEST_SLOT_ZERO, TEST_MAT_ID_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_set_material(&comp, MESH_3D_MAX_MATERIAL_OVERRIDES, TEST_MAT_ID_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_update_bounds(NULL, &trans, &box), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_update_bounds(&comp, NULL, &box), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_component_update_bounds(&comp, &trans, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skybox_component_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    const ComponentReflectionDesc *desc = mesh_3d_component_get_reflection_desc();
    TEST_CHECK_TRUE(ctx, desc != NULL);
    TEST_CHECK_CSTR_EQ(ctx, desc->component_type_name, COMPONENT_NAME_STATIC_MESH_3D);
    TEST_CHECK_SIZE_EQ(ctx, desc->component_size_bytes, sizeof(StaticMesh3DComponent));

    const ComponentReflectionDesc *sky_desc = skybox_component_get_reflection_desc();
    TEST_CHECK_TRUE(ctx, sky_desc != NULL);
    TEST_CHECK_CSTR_EQ(ctx, sky_desc->component_type_name, COMPONENT_NAME_SKYBOX);
    TEST_CHECK_SIZE_EQ(ctx, sky_desc->component_size_bytes, sizeof(SkyboxComponent));
}

static const TestCaseDesc MESH_3D_COMP_CASES[] = {
    { TEST_MESH_3D_COMP_CASE_NOMINAL, test_mesh_3d_comp_nominal_and_bounds },
    { TEST_MESH_3D_COMP_CASE_GUARDS, test_mesh_3d_comp_guards_and_reflection }
};

void test_mesh_3d_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MESH_3D_COMP_SUITE_NAME;
    suite.cases = MESH_3D_COMP_CASES;
    suite.case_count = sizeof(MESH_3D_COMP_CASES) / sizeof(MESH_3D_COMP_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
