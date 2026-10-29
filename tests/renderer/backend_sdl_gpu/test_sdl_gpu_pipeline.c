#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline_defs.h"

static void test_sdl_gpu_pipeline_create_and_destroy(TestCaseContext *ctx)
{
    RhiGraphicsPipelineDesc desc;
    memset(&desc, SDL_GPU_BYTE_ZERO, sizeof(desc));
    desc.shader_vertex = (RhiShaderHandle){ TEST_PIPE_SLOT_ZERO, TEST_PIPE_GEN_VALID };
    desc.shader_fragment = (RhiShaderHandle){ TEST_PIPE_SLOT_ONE, TEST_PIPE_GEN_VALID };
    desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    desc.vertex_layout.binding_count = SDL_GPU_COUNT_ONE;
    desc.vertex_layout.bindings[0].slot = TEST_PIPE_SLOT_ZERO;
    desc.vertex_layout.bindings[0].stride_bytes = TEST_PIPE_STRIDE_THIRTYTWO;
    desc.vertex_layout.bindings[0].step_rate = RHI_VERTEX_STEP_PER_VERTEX;
    desc.vertex_layout.attribute_count = SDL_GPU_COUNT_ONE;
    desc.vertex_layout.attributes[0].location = TEST_PIPE_SLOT_ZERO;
    desc.vertex_layout.attributes[0].buffer_slot = TEST_PIPE_SLOT_ZERO;
    desc.vertex_layout.attributes[0].format = RHI_VERTEX_FORMAT_FLOAT3;
    desc.vertex_layout.attributes[0].offset_bytes = TEST_PIPE_OFFSET_ZERO;

    SDL_GPUGraphicsPipeline *pipe = NULL;
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_create(
        NULL,
        &desc,
        NULL,
        NULL,
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        &pipe));

    sdl_gpu_pipeline_destroy(NULL, pipe);
}

static void test_sdl_gpu_pipeline_guards(TestCaseContext *ctx)
{
    SDL_GPUGraphicsPipeline *pipe = NULL;
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_create(
        NULL,
        NULL,
        NULL,
        NULL,
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        &pipe), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiGraphicsPipelineDesc desc;
    memset(&desc, SDL_GPU_BYTE_ZERO, sizeof(desc));
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_create(
        NULL,
        &desc,
        NULL,
        NULL,
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    sdl_gpu_pipeline_destroy(NULL, NULL);
}

static const TestCaseDesc PIPELINE_TEST_CASES[] = {
    { TEST_SDL_GPU_PIPELINE_CASE_CREATE, test_sdl_gpu_pipeline_create_and_destroy },
    { TEST_SDL_GPU_PIPELINE_CASE_GUARDS, test_sdl_gpu_pipeline_guards }
};

void test_sdl_gpu_pipeline_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL_GPU_PIPELINE_SUITE_NAME;
    suite.cases = PIPELINE_TEST_CASES;
    suite.case_count = sizeof(PIPELINE_TEST_CASES) / sizeof(PIPELINE_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
