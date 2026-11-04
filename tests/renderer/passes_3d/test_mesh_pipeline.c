#include "renderer/passes_3d/test_mesh_pipeline.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_view_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "renderer/passes_3d/mesh_pipeline.h"

static void test_pipeline(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    RhiPipelineHandle pipeline = RHI_PIPELINE_HANDLE_INVALID;
    RhiPipelineHandle decal_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    StringView vertex = string_view_from_cstr(FPS_GPU_VERTEX_SHADER);
    StringView fragment = string_view_from_cstr(FPS_GPU_FRAGMENT_SHADER);
    StringView decal_vert = string_view_from_cstr(FPS_GPU_DECAL_VERTEX_SHADER);
    StringView decal_frag = string_view_from_cstr(FPS_GPU_DECAL_FRAGMENT_SHADER);
    TEST_CHECK_OK(context, mesh_pipeline_create(&fixture.device, context->allocator, &fixture.vfs, vertex, fragment, false, &pipeline));
    TEST_CHECK_OK(context, mesh_pipeline_create_decals(&fixture.device, context->allocator, &fixture.vfs, decal_vert, decal_frag, &decal_pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&fixture.device, decal_pipeline));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&fixture.device, pipeline));
    fixture.backend.fail_shader_alloc = true;
    TEST_CHECK_TRUE(context, mesh_pipeline_create(&fixture.device, context->allocator, &fixture.vfs, vertex, fragment, false, &pipeline) != ENGINE_RESULT_OK);
    fixture.backend.fail_shader_alloc = false;
    fixture.backend.fail_pipeline_alloc = true;
    TEST_CHECK_TRUE(context, mesh_pipeline_create(&fixture.device, context->allocator, &fixture.vfs, vertex, fragment, false, &pipeline) != ENGINE_RESULT_OK);
    TEST_CHECK_RESULT(context, mesh_pipeline_create(NULL, context->allocator, &fixture.vfs, vertex, fragment, false, &pipeline), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_mesh_pipeline_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MESH_PIPELINE_CASE, test_pipeline}};
    TestSuiteDesc suite = {TEST_MESH_PIPELINE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
