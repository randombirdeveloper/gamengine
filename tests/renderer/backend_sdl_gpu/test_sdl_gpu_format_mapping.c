#include "renderer/backend_sdl_gpu/test_sdl_gpu_format_mapping.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_format_mapping_defs.h"

static void test_sdl_gpu_map_texture_and_vertex_formats(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_RGBA8_UNORM, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    SDL_GPUTextureFormat tf = SDL_GPU_TEXTUREFORMAT_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_RGBA8_UNORM, &tf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)tf, (uint32_t)SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);

    TEST_CHECK_OK(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_RGBA8_SRGB, &tf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)tf, (uint32_t)SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB);

    TEST_CHECK_OK(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_BGRA8_UNORM, &tf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)tf, (uint32_t)SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);

    TEST_CHECK_OK(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_D32_FLOAT, &tf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)tf, (uint32_t)SDL_GPU_TEXTUREFORMAT_D32_FLOAT);

    TEST_CHECK_RESULT(ctx, sdl_gpu_map_texture_format(RHI_TEXTURE_FORMAT_UNKNOWN, &tf), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_FLOAT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    SDL_GPUVertexElementFormat vf = SDL_GPU_VERTEXELEMENTFORMAT_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_FLOAT, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_FLOAT);

    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_FLOAT2, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2);

    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_FLOAT3, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3);

    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_FLOAT4, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4);

    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_UBYTE4_NORM, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM);

    TEST_CHECK_OK(ctx, sdl_gpu_map_vertex_format(RHI_VERTEX_FORMAT_UBYTE4, &vf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vf, (uint32_t)SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4);
}

static void test_sdl_gpu_map_pipeline_states_and_modes(TestCaseContext *ctx)
{
    SDL_GPUPrimitiveType pt;
    TEST_CHECK_OK(ctx, sdl_gpu_map_primitive_topology(RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, &pt));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)pt, (uint32_t)SDL_GPU_PRIMITIVETYPE_TRIANGLELIST);

    SDL_GPUPresentMode pm;
    TEST_CHECK_OK(ctx, sdl_gpu_map_present_mode(SDL_GPU_SWAPCHAIN_MODE_VSYNC, &pm));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)pm, (uint32_t)SDL_GPU_PRESENTMODE_VSYNC);

    TEST_CHECK_OK(ctx, sdl_gpu_map_present_mode(SDL_GPU_SWAPCHAIN_MODE_IMMEDIATE, &pm));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)pm, (uint32_t)SDL_GPU_PRESENTMODE_IMMEDIATE);

    TEST_CHECK_OK(ctx, sdl_gpu_map_present_mode(SDL_GPU_SWAPCHAIN_MODE_MAILBOX, &pm));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)pm, (uint32_t)SDL_GPU_PRESENTMODE_MAILBOX);

    TEST_CHECK_RESULT(ctx, sdl_gpu_map_present_mode(NULL, &pm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_map_present_mode(TEST_FMT_UNKNOWN_MODE, &pm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc FORMAT_MAPPING_CASES[] = {
    { TEST_FMT_CASE_TEXTURE_VERTEX, test_sdl_gpu_map_texture_and_vertex_formats },
    { TEST_FMT_CASE_PIPELINE_STATES, test_sdl_gpu_map_pipeline_states_and_modes }
};

void test_sdl_gpu_format_mapping_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FMT_SUITE_NAME;
    suite.cases = FORMAT_MAPPING_CASES;
    suite.case_count = sizeof(FORMAT_MAPPING_CASES) / sizeof(FORMAT_MAPPING_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
