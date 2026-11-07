#include "renderer/passes_3d/test_mesh_pipeline.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/mesh_pipeline.h"
#include "renderer/passes_3d/test_mesh_pipeline_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static void test_pipeline(TestCaseContext *context)
{
    MockRhiDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, mock_rhi_device_init(&backend, context->allocator));
    mock_rhi_device_get_rhi_device(&backend, &device);

    VfsContext vfs = {0};
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, false, &mock));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_MESH_PIPELINE_SCHEME_SHADERS),
        I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    uint8_t dummy_data[TEST_MESH_PIPELINE_DUMMY_LEN] = {0};
    ByteSpan span = {dummy_data, sizeof(dummy_data)};
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(mock,
        string_view_from_cstr(TEST_MESH_PIPELINE_NAME_VERT), span, TEST_MESH_PIPELINE_TIMESTAMP));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(mock,
        string_view_from_cstr(TEST_MESH_PIPELINE_NAME_FRAG), span, TEST_MESH_PIPELINE_TIMESTAMP));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(mock,
        string_view_from_cstr(TEST_MESH_PIPELINE_NAME_DECAL_VERT), span, TEST_MESH_PIPELINE_TIMESTAMP));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(mock,
        string_view_from_cstr(TEST_MESH_PIPELINE_NAME_DECAL_FRAG), span, TEST_MESH_PIPELINE_TIMESTAMP));

    RhiPipelineHandle pipeline = RHI_PIPELINE_HANDLE_INVALID;
    RhiPipelineHandle decal_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    StringView vertex = string_view_from_cstr(TEST_MESH_PIPELINE_URI_VERT);
    StringView fragment = string_view_from_cstr(TEST_MESH_PIPELINE_URI_FRAG);
    StringView decal_vert = string_view_from_cstr(TEST_MESH_PIPELINE_URI_DECAL_VERT);
    StringView decal_frag = string_view_from_cstr(TEST_MESH_PIPELINE_URI_DECAL_FRAG);

    TEST_CHECK_OK(context, mesh_pipeline_create(&device, context->allocator, &vfs, vertex, fragment, false, &pipeline));
    TEST_CHECK_OK(context, mesh_pipeline_create_decals(&device, context->allocator, &vfs, decal_vert, decal_frag, &decal_pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&device, decal_pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&device, pipeline));
    MeshPipelineShaderConfig config = {.vertex_uri = vertex, .fragment_uri = fragment, .fragment_uniform_count = U32_ONE};
    TEST_CHECK_OK(context, mesh_pipeline_create_configured(&device, context->allocator, &vfs, &config, &pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&device, pipeline));
    config.skinned = true;
    TEST_CHECK_OK(context, mesh_pipeline_create_configured(&device, context->allocator, &vfs, &config, &pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&device, pipeline));
    TEST_CHECK_RESULT(context, mesh_pipeline_create_configured(&device, context->allocator, &vfs, NULL, &pipeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    backend.fail_shader_alloc = true;
    TEST_CHECK_TRUE(context, mesh_pipeline_create(&device, context->allocator, &vfs, vertex, fragment, false, &pipeline) != ENGINE_RESULT_OK);
    backend.fail_shader_alloc = false;
    backend.fail_pipeline_alloc = true;
    TEST_CHECK_TRUE(context, mesh_pipeline_create(&device, context->allocator, &vfs, vertex, fragment, false, &pipeline) != ENGINE_RESULT_OK);
    TEST_CHECK_RESULT(context, mesh_pipeline_create(NULL, context->allocator, &vfs, vertex, fragment, false, &pipeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    TEST_CHECK_OK(context, mock_rhi_device_cleanup(&backend));
}

void test_mesh_pipeline_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MESH_PIPELINE_CASE, test_pipeline}};
    TestSuiteDesc suite = {TEST_MESH_PIPELINE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
