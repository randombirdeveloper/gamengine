#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ring.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ring.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ring_defs.h"

static void test_sdl_gpu_upload_ring_headless(TestCaseContext *ctx)
{
    SdlGpuUploadRing ring;
    sdl_gpu_upload_ring_init(&ring, NULL, TEST_UPLOAD_RING_SEGMENT_SIZE);
    TEST_CHECK_TRUE(ctx, ring.is_initialized);
    TEST_CHECK_U32_EQ(ctx, ring.active_slot, SDL_GPU_UPLOAD_RING_INDEX_ZERO);

    sdl_gpu_upload_ring_begin_frame(&ring, SDL_GPU_UPLOAD_RING_COUNT_ONE);
    TEST_CHECK_U32_EQ(ctx, ring.active_slot, SDL_GPU_UPLOAD_RING_COUNT_ONE);

    uint8_t dummy_buf[TEST_UPLOAD_RING_BUFFER_BYTES] = {0};
    TEST_CHECK_OK(ctx, sdl_gpu_upload_ring_buffer(
        &ring, NULL, NULL, NULL, (SDL_GPUBuffer *)TEST_UPLOAD_RING_DUMMY_PTR,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, dummy_buf, sizeof(dummy_buf)));

    uint32_t dummy_tex[TEST_UPLOAD_RING_TEXTURE_DIM * TEST_UPLOAD_RING_TEXTURE_DIM] = {0};
    TEST_CHECK_OK(ctx, sdl_gpu_upload_ring_texture(
        &ring, NULL, NULL, NULL, (SDL_GPUTexture *)TEST_UPLOAD_RING_DUMMY_PTR,
        SDL_GPU_UPLOAD_RING_INDEX_ZERO, SDL_GPU_UPLOAD_RING_INDEX_ZERO,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, SDL_GPU_UPLOAD_RING_OFFSET_ZERO,
        TEST_UPLOAD_RING_TEXTURE_DIM, TEST_UPLOAD_RING_TEXTURE_DIM,
        dummy_tex, TEST_UPLOAD_RING_PITCH_BYTES));

    sdl_gpu_upload_ring_cleanup(&ring, NULL);
    TEST_CHECK_TRUE(ctx, !ring.is_initialized);
}

static void test_sdl_gpu_upload_ring_guards(TestCaseContext *ctx)
{
    SdlGpuUploadRing ring;
    sdl_gpu_upload_ring_init(&ring, NULL, TEST_UPLOAD_RING_SEGMENT_SIZE);

    uint8_t dummy_buf[TEST_UPLOAD_RING_BUFFER_BYTES] = {0};
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_buffer(
        &ring, NULL, NULL, NULL, NULL, SDL_GPU_UPLOAD_RING_OFFSET_ZERO, dummy_buf, sizeof(dummy_buf)),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_buffer(
        &ring, NULL, NULL, NULL, (SDL_GPUBuffer *)TEST_UPLOAD_RING_DUMMY_PTR, SDL_GPU_UPLOAD_RING_OFFSET_ZERO, NULL, sizeof(dummy_buf)),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_buffer(
        &ring, NULL, NULL, NULL, (SDL_GPUBuffer *)TEST_UPLOAD_RING_DUMMY_PTR, SDL_GPU_UPLOAD_RING_OFFSET_ZERO, dummy_buf, SDL_GPU_UPLOAD_RING_OFFSET_ZERO),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_texture(
        &ring, NULL, NULL, NULL, NULL,
        SDL_GPU_UPLOAD_RING_INDEX_ZERO, SDL_GPU_UPLOAD_RING_INDEX_ZERO,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, SDL_GPU_UPLOAD_RING_OFFSET_ZERO,
        TEST_UPLOAD_RING_TEXTURE_DIM, TEST_UPLOAD_RING_TEXTURE_DIM,
        dummy_buf, TEST_UPLOAD_RING_PITCH_BYTES),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_texture(
        &ring, NULL, NULL, NULL, (SDL_GPUTexture *)TEST_UPLOAD_RING_DUMMY_PTR,
        SDL_GPU_UPLOAD_RING_INDEX_ZERO, SDL_GPU_UPLOAD_RING_INDEX_ZERO,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, SDL_GPU_UPLOAD_RING_OFFSET_ZERO,
        TEST_UPLOAD_RING_TEXTURE_DIM, TEST_UPLOAD_RING_TEXTURE_DIM,
        NULL, TEST_UPLOAD_RING_PITCH_BYTES),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_texture(
        &ring, NULL, NULL, NULL, (SDL_GPUTexture *)TEST_UPLOAD_RING_DUMMY_PTR,
        SDL_GPU_UPLOAD_RING_INDEX_ZERO, SDL_GPU_UPLOAD_RING_INDEX_ZERO,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, SDL_GPU_UPLOAD_RING_OFFSET_ZERO,
        SDL_GPU_UPLOAD_RING_COUNT_ZERO, TEST_UPLOAD_RING_TEXTURE_DIM,
        dummy_buf, TEST_UPLOAD_RING_PITCH_BYTES),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_upload_ring_texture(
        &ring, NULL, NULL, NULL, (SDL_GPUTexture *)TEST_UPLOAD_RING_DUMMY_PTR,
        SDL_GPU_UPLOAD_RING_INDEX_ZERO, SDL_GPU_UPLOAD_RING_INDEX_ZERO,
        SDL_GPU_UPLOAD_RING_OFFSET_ZERO, SDL_GPU_UPLOAD_RING_OFFSET_ZERO,
        TEST_UPLOAD_RING_TEXTURE_DIM, TEST_UPLOAD_RING_TEXTURE_DIM,
        dummy_buf, SDL_GPU_UPLOAD_RING_COUNT_ZERO),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    sdl_gpu_upload_ring_init(NULL, NULL, SDL_GPU_UPLOAD_RING_OFFSET_ZERO);
    sdl_gpu_upload_ring_cleanup(NULL, NULL);
    sdl_gpu_upload_ring_begin_frame(NULL, SDL_GPU_UPLOAD_RING_OFFSET_ZERO);
}

static const TestCaseDesc UPLOAD_RING_TEST_CASES[] = {
    { TEST_UPLOAD_RING_CASE_HEADLESS, test_sdl_gpu_upload_ring_headless },
    { TEST_UPLOAD_RING_CASE_GUARDS, test_sdl_gpu_upload_ring_guards }
};

void test_sdl_gpu_upload_ring_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_UPLOAD_RING_SUITE_NAME;
    suite.cases = UPLOAD_RING_TEST_CASES;
    suite.case_count = sizeof(UPLOAD_RING_TEST_CASES) / sizeof(UPLOAD_RING_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}