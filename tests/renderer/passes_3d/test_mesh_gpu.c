#include "renderer/passes_3d/test_mesh_gpu.h"
#include "framework/test_assertions.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "renderer/passes_3d/mesh_gpu.h"

static void test_upload(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    Vertex3D vertices[U32_ONE] = {0};
    uint32_t indices[U32_ONE] = {U32_ZERO};
    AssetMesh3D source = {0};
    source.vertices = vertices;
    source.indices = indices;
    source.vertex_count = U32_ONE;
    source.index_count = U32_ONE;
    MeshGpu mesh = {0};
    TEST_CHECK_OK(context, mesh_gpu_upload(&fixture.device, &source, &mesh));
    TEST_CHECK_U32_EQ(context, mesh.index_count, U32_ONE);
    TEST_CHECK_OK(context, mesh_gpu_release(&fixture.device, &mesh));
    fixture.backend.fail_buffer_alloc = true;
    TEST_CHECK_TRUE(context, mesh_gpu_upload(&fixture.device, &source, &mesh) != ENGINE_RESULT_OK);
    fixture.backend.fail_buffer_alloc = false;
    indices[INDEX_FIRST] = U32_ONE;
    TEST_CHECK_RESULT(context, mesh_gpu_upload(&fixture.device, &source, &mesh), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(context, mesh_gpu_upload(NULL, &source, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_mesh_gpu_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MESH_GPU_CASE, test_upload}};
    TestSuiteDesc suite = {TEST_MESH_GPU_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
