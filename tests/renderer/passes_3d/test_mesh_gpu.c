#include "renderer/passes_3d/test_mesh_gpu.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/mesh_gpu.h"
#include "renderer/passes_3d/test_mesh_gpu_defs.h"

static void test_upload(TestCaseContext *context)
{
    MockRhiDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, mock_rhi_device_init(&backend, context->allocator));
    mock_rhi_device_get_rhi_device(&backend, &device);
    Vertex3D vertices[U32_ONE] = {0};
    uint32_t indices[U32_ONE] = {U32_ZERO};
    AssetMesh3D source = {0};
    source.vertices = vertices;
    source.indices = indices;
    source.vertex_count = U32_ONE;
    source.index_count = U32_ONE;
    MeshGpu mesh = {0};
    TEST_CHECK_OK(context, mesh_gpu_upload(&device, &source, &mesh));
    TEST_CHECK_U32_EQ(context, mesh.index_count, U32_ONE);
    TEST_CHECK_OK(context, mesh_gpu_release(&device, &mesh));
    backend.fail_buffer_alloc = true;
    TEST_CHECK_TRUE(context, mesh_gpu_upload(&device, &source, &mesh) != ENGINE_RESULT_OK);
    backend.fail_buffer_alloc = false;
    indices[INDEX_FIRST] = U32_ONE;
    TEST_CHECK_RESULT(context, mesh_gpu_upload(&device, &source, &mesh), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(context, mesh_gpu_upload(NULL, &source, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, mock_rhi_device_cleanup(&backend));
}

void test_mesh_gpu_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MESH_GPU_CASE, test_upload}};
    TestSuiteDesc suite = {TEST_MESH_GPU_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
