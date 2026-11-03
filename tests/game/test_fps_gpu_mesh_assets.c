#include "game/test_fps_gpu_mesh_assets.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_mesh_assets.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_mesh_assets_defs.h"

static void test_assets(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView view = {0};
    view.allocator = context->allocator;
    view.device = &fixture.device;
    for (uint32_t index = U32_ZERO; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        view.meshes[index].vertices = RHI_BUFFER_HANDLE_INVALID;
        view.meshes[index].indices = RHI_BUFFER_HANDLE_INVALID;
    }
    TEST_CHECK_RESULT(context, fps_gpu_mesh_assets_upload(NULL, &fixture.vfs), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_mesh_assets_upload(&view, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_mesh_assets_upload(&view, &fixture.vfs));
    for (uint32_t index = U32_ONE; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        TEST_CHECK_TRUE(context, view.meshes[index].index_count > U32_ZERO);
        TEST_CHECK_TRUE(context, rhi_texture_handle_is_valid(view.albedos[index]));
        TEST_CHECK_OK(context, rhi_device_destroy_texture(&fixture.device, view.albedos[index]));
        TEST_CHECK_OK(context, mesh_gpu_release(&fixture.device, &view.meshes[index]));
    }
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_mesh_assets_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_GPU_MESH_ASSETS_CASE, test_assets}};
    TestSuiteDesc suite = {TEST_FPS_GPU_MESH_ASSETS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
