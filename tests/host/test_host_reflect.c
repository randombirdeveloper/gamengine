#include "host/test_host_reflect.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_entity.h"
#include "host/host_internal.h"
#include "host/host_reflect.h"
#include "host/test_host_reflect_defs.h"

typedef struct SampleComponent {
    int32_t value;
} SampleComponent;

static void test_host_reflect_catalog(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    EcsWorld *world = host_internal_get_ecs_world(host);
    SceneManager *mgr = host_internal_get_scene_manager(host);
    TEST_CHECK_NOT_NULL(ctx, world);
    TEST_CHECK_NOT_NULL(ctx, mgr);

    ComponentDescriptor comp_desc = {
        .name = TEST_COMP_NAME_SAMPLE,
        .size = sizeof(SampleComponent),
        .alignment = _Alignof(SampleComponent)
    };
    ComponentTypeId comp_tid = 0U;
    res = ecs_world_register_component(world, &comp_desc, &comp_tid);
    TEST_CHECK_OK(ctx, res);

    static const PropertyFieldDesc fields[] = {
        { TEST_COMP_FIELD_VALUE, PROPERTY_FIELD_INT32, offsetof(SampleComponent, value), sizeof(int32_t) }
    };
    ComponentReflectionDesc refl_desc = {
        .component_type_name = TEST_COMP_NAME_SAMPLE,
        .schema_version = TEST_COMP_SCHEMA_VERSION,
        .component_size_bytes = sizeof(SampleComponent),
        .component_alignment_bytes = _Alignof(SampleComponent),
        .fields = fields,
        .field_count = 1U
    };
    res = scene_manager_register_component(mgr, comp_tid, &refl_desc);
    TEST_CHECK_OK(ctx, res);

    uint32_t comp_count = host_reflect_component_count(host);
    TEST_CHECK_TRUE(ctx, comp_count >= HOST_U32_ONE);

    uint32_t idx = comp_count - HOST_U32_ONE;
    TEST_CHECK_CSTR_EQ(ctx, host_reflect_component_name(host, idx), TEST_COMP_NAME_SAMPLE);
    TEST_CHECK_U32_EQ(ctx, host_reflect_field_count(host, idx), HOST_U32_ONE);
    TEST_CHECK_CSTR_EQ(ctx, host_reflect_field_name(host, idx, 0U), TEST_COMP_FIELD_VALUE);
    TEST_CHECK_U32_EQ(ctx, host_reflect_field_kind(host, idx, 0U), (uint32_t)PROPERTY_FIELD_INT32);

    uint64_t handle = HOST_U64_ZERO;
    res = host_entity_create(host, &handle);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, host_reflect_has_component(host, handle, TEST_COMP_NAME_SAMPLE));

    res = host_reflect_add_component(host, handle, TEST_COMP_NAME_SAMPLE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, host_reflect_has_component(host, handle, TEST_COMP_NAME_SAMPLE));
    TEST_CHECK_OK(ctx, host_reflect_set_field_int(host, handle, TEST_COMP_NAME_SAMPLE, TEST_COMP_FIELD_VALUE, TEST_SAMPLE_FIELD_INT_VAL));
    int32_t read_int = (int32_t)HOST_U32_ZERO;
    TEST_CHECK_OK(ctx, host_reflect_get_field_int(host, handle, TEST_COMP_NAME_SAMPLE, TEST_COMP_FIELD_VALUE, &read_int));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)read_int, (uint32_t)TEST_SAMPLE_FIELD_INT_VAL);

    res = host_reflect_add_component(host, handle, HOST_REFL_NAME_CAMERA);
    TEST_CHECK_OK(ctx, res);
    float fov_val = TEST_CAMERA_FOV_VAL;
    TEST_CHECK_OK(ctx, host_reflect_set_field_floats(host, handle, HOST_REFL_NAME_CAMERA, HOST_REFL_FIELD_FOV, &fov_val, HOST_U32_ONE));
    float read_fov = HOST_F32_ZERO;
    TEST_CHECK_OK(ctx, host_reflect_get_field_floats(host, handle, HOST_REFL_NAME_CAMERA, HOST_REFL_FIELD_FOV, &read_fov, HOST_U32_ONE));
    TEST_CHECK_FLOAT_NEAR(ctx, read_fov, TEST_CAMERA_FOV_VAL, HOST_ZOOM_MIN);

    res = host_reflect_remove_component(host, handle, TEST_COMP_NAME_SAMPLE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, host_reflect_has_component(host, handle, TEST_COMP_NAME_SAMPLE));

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_reflect_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_U32_EQ(ctx, host_reflect_component_count(NULL), HOST_U32_ZERO);
    TEST_CHECK_CSTR_EQ(ctx, host_reflect_component_name(NULL, 0U), "");
    TEST_CHECK_U32_EQ(ctx, host_reflect_field_count(NULL, 0U), HOST_U32_ZERO);
    TEST_CHECK_CSTR_EQ(ctx, host_reflect_field_name(NULL, 0U, 0U), "");
    TEST_CHECK_U32_EQ(ctx, host_reflect_field_kind(NULL, 0U, 0U), HOST_U32_ZERO);

    TEST_CHECK_FALSE(ctx, host_reflect_has_component(NULL, 0ULL, NULL));

    EngineResult res = host_reflect_add_component(NULL, 0ULL, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_reflect_remove_component(NULL, 0ULL, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc HOST_REFLECT_TEST_CASES[] = {
    { TEST_CASE_HOST_REFLECT_CATALOG, test_host_reflect_catalog },
    { TEST_CASE_HOST_REFLECT_INVALID_ARGS, test_host_reflect_invalid_args }
};

void test_host_reflect_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_REFLECT_SUITE_NAME,
        .cases = HOST_REFLECT_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_REFLECT_TEST_CASES) / sizeof(HOST_REFLECT_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
