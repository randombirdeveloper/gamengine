#include "renderer/backend_sdl_gpu/test_sdl_gpu_state_mapping.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_state_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_state_mapping_defs.h"

static void test_sdl_gpu_state_raster_and_depth(TestCaseContext *ctx)
{
    SDL_GPUCullMode cm;
    TEST_CHECK_OK(ctx, sdl_gpu_map_cull_mode(RHI_CULL_MODE_BACK, &cm));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)cm, (uint32_t)SDL_GPU_CULLMODE_BACK);

    SDL_GPUFillMode fm;
    TEST_CHECK_OK(ctx, sdl_gpu_map_fill_mode(RHI_FILL_MODE_SOLID, &fm));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)fm, (uint32_t)SDL_GPU_FILLMODE_FILL);

    SDL_GPUCompareOp co;
    TEST_CHECK_OK(ctx, sdl_gpu_map_compare_op(RHI_COMPARE_OP_LESS_OR_EQUAL, &co));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)co, (uint32_t)SDL_GPU_COMPAREOP_LESS_OR_EQUAL);

    TEST_CHECK_RESULT(ctx, sdl_gpu_map_cull_mode((RhiCullMode)TEST_STATE_INVALID_ENUM, &cm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_map_fill_mode((RhiFillMode)TEST_STATE_INVALID_ENUM, &fm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_map_compare_op((RhiCompareOp)TEST_STATE_INVALID_ENUM, &co), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_sdl_gpu_state_blend_and_ops(TestCaseContext *ctx)
{
    SDL_GPUBlendFactor bf;
    TEST_CHECK_OK(ctx, sdl_gpu_map_blend_factor(RHI_BLEND_FACTOR_SRC_ALPHA, &bf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)bf, (uint32_t)SDL_GPU_BLENDFACTOR_SRC_ALPHA);

    SDL_GPUBlendOp bo;
    TEST_CHECK_OK(ctx, sdl_gpu_map_blend_op(RHI_BLEND_OP_ADD, &bo));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)bo, (uint32_t)SDL_GPU_BLENDOP_ADD);

    SDL_GPUFilter flt;
    TEST_CHECK_OK(ctx, sdl_gpu_map_filter(RHI_FILTER_MODE_LINEAR, &flt));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)flt, (uint32_t)SDL_GPU_FILTER_LINEAR);

    SDL_GPUSamplerAddressMode am;
    TEST_CHECK_OK(ctx, sdl_gpu_map_address_mode(RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE, &am));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)am, (uint32_t)SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE);

    SDL_GPULoadOp lo;
    TEST_CHECK_OK(ctx, sdl_gpu_map_load_op(RHI_LOAD_OP_CLEAR, &lo));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)lo, (uint32_t)SDL_GPU_LOADOP_CLEAR);

    SDL_GPUStoreOp so;
    TEST_CHECK_OK(ctx, sdl_gpu_map_store_op(RHI_STORE_OP_STORE, &so));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)so, (uint32_t)SDL_GPU_STOREOP_STORE);

    TEST_CHECK_RESULT(ctx, sdl_gpu_map_blend_factor((RhiBlendFactor)TEST_STATE_INVALID_ENUM, &bf), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_map_blend_op((RhiBlendOp)TEST_STATE_INVALID_ENUM, &bo), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc STATE_MAPPING_CASES[] = {
    { TEST_STATE_CASE_RASTER_DEPTH, test_sdl_gpu_state_raster_and_depth },
    { TEST_STATE_CASE_BLEND_OPS, test_sdl_gpu_state_blend_and_ops }
};

void test_sdl_gpu_state_mapping_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_STATE_SUITE_NAME;
    suite.cases = STATE_MAPPING_CASES;
    suite.case_count = sizeof(STATE_MAPPING_CASES) / sizeof(STATE_MAPPING_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
