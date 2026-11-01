#include "renderer/rhi/test_rhi_device.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/rhi/rhi_device.h"
#include "renderer/rhi/test_rhi_device_defs.h"

typedef struct MockDeviceState {
    uint32_t call_count;
} MockDeviceState;

static EngineResult mock_create_buffer(void *state, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    (void)desc;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiBufferHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_buffer(void *state, RhiBufferHandle handle)
{
    (void)handle;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_update_buffer(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    (void)handle; (void)offset_bytes; (void)data; (void)size_bytes;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_create_texture(void *state, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    (void)desc;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiTextureHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_texture(void *state, RhiTextureHandle handle)
{
    (void)handle;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_update_texture(
    void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes)
{
    (void)handle; (void)mip_level; (void)layer; (void)x; (void)y;
    (void)width; (void)height; (void)pixels; (void)pitch_bytes;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_create_sampler(void *state, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    (void)desc;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiSamplerHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_sampler(void *state, RhiSamplerHandle handle)
{
    (void)handle;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_create_shader(void *state, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    (void)desc;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiShaderHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_shader(void *state, RhiShaderHandle handle)
{
    (void)handle;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_create_pipeline(void *state, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle)
{
    (void)desc;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiPipelineHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_pipeline(void *state, RhiPipelineHandle handle)
{
    (void)handle;
    ((MockDeviceState *)state)->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_acquire_swapchain_texture(void *state, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_handle = (RhiTextureHandle){ TEST_DEV_SLOT_INDEX, TEST_DEV_GENERATION };
    *out_width = TEST_DEV_SWAPCHAIN_WIDTH;
    *out_height = TEST_DEV_SWAPCHAIN_HEIGHT;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_begin_frame(void *state, RhiFrameInfo *out_info)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_info = (RhiFrameInfo){ .width = TEST_DEV_SWAPCHAIN_WIDTH, .height = TEST_DEV_SWAPCHAIN_HEIGHT, .frame_index = 0, .present_mode = RHI_PRESENT_MODE_VSYNC, .is_renderable = true };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_get_frame_info(void *state, RhiFrameInfo *out_info)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_info = (RhiFrameInfo){ .width = TEST_DEV_SWAPCHAIN_WIDTH, .height = TEST_DEV_SWAPCHAIN_HEIGHT, .frame_index = 0, .present_mode = RHI_PRESENT_MODE_VSYNC, .is_renderable = true };
    return ENGINE_RESULT_OK;
}

static EngineResult mock_submit_command_list(void *state, const RhiCmdList *cmd_list)
{
    (void)cmd_list;
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_end_frame(void *state)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_wait_idle(void *state)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_get_supported_shader_formats(void *state, uint32_t *out_formats)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    *out_formats = RHI_SHADER_FORMAT_SPIRV;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_device(void *state)
{
    MockDeviceState *s = (MockDeviceState *)state;
    s->call_count += TEST_DEV_CALL_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

static const RhiDeviceVTable s_mock_vtable = {
    .create_buffer = mock_create_buffer, .destroy_buffer = mock_destroy_buffer,
    .update_buffer = mock_update_buffer, .create_texture = mock_create_texture,
    .destroy_texture = mock_destroy_texture, .update_texture = mock_update_texture,
    .create_sampler = mock_create_sampler, .destroy_sampler = mock_destroy_sampler,
    .create_shader = mock_create_shader, .destroy_shader = mock_destroy_shader,
    .create_pipeline = mock_create_pipeline, .destroy_pipeline = mock_destroy_pipeline,
    .acquire_swapchain_texture = mock_acquire_swapchain_texture,
    .begin_frame = mock_begin_frame, .get_frame_info = mock_get_frame_info,
    .submit_command_list = mock_submit_command_list, .end_frame = mock_end_frame,
    .wait_idle = mock_wait_idle, .get_supported_shader_formats = mock_get_supported_shader_formats,
    .destroy_device = mock_destroy_device
};

static void test_rhi_device_dispatch_all(TestCaseContext *ctx)
{
    MockDeviceState state = { .call_count = TEST_DEV_CALL_COUNT_ZERO };
    RhiDevice dev = { .vtable = &s_mock_vtable, .state = &state };

    RhiBufferDesc b_desc = { .size_bytes = TEST_DEV_BUFFER_SIZE, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    RhiBufferHandle b_handle = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&dev, &b_desc, &b_handle));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(b_handle));
    TEST_CHECK_OK(ctx, rhi_device_update_buffer(&dev, b_handle, TEST_DEV_OFFSET_ZERO, NULL, TEST_DEV_BUFFER_SIZE));
    TEST_CHECK_OK(ctx, rhi_device_destroy_buffer(&dev, b_handle));

    RhiTextureDesc t_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_DEV_TEX_SIZE, .height = TEST_DEV_TEX_SIZE,
        .layer_count = RHI_COUNT_ONE, .mip_levels = RHI_COUNT_ONE,
        .sample_count = RHI_COUNT_ONE, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle t_handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&dev, &t_desc, &t_handle));
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(t_handle));
    TEST_CHECK_OK(ctx, rhi_device_update_texture(&dev, t_handle, TEST_DEV_OFFSET_ZERO, TEST_DEV_OFFSET_ZERO, TEST_DEV_OFFSET_ZERO, TEST_DEV_OFFSET_ZERO, TEST_DEV_TEX_SIZE, TEST_DEV_TEX_SIZE, NULL, TEST_DEV_PITCH_BYTES));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&dev, t_handle));

    RhiSamplerDesc smp_desc = { .max_anisotropy = RHI_FLOAT_ONE };
    RhiSamplerHandle smp_handle = RHI_SAMPLER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&dev, &smp_desc, &smp_handle));
    TEST_CHECK_TRUE(ctx, rhi_sampler_handle_is_valid(smp_handle));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&dev, smp_handle));

    RhiShaderDesc sh_desc = { .stage = RHI_SHADER_STAGE_VERTEX };
    RhiShaderHandle sh_handle = RHI_SHADER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_shader(&dev, &sh_desc, &sh_handle));
    TEST_CHECK_TRUE(ctx, rhi_shader_handle_is_valid(sh_handle));
    TEST_CHECK_OK(ctx, rhi_device_destroy_shader(&dev, sh_handle));

    RhiGraphicsPipelineDesc pipe_desc = {0};
    RhiPipelineHandle pipe_handle = RHI_PIPELINE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&dev, &pipe_desc, &pipe_handle));
    TEST_CHECK_TRUE(ctx, rhi_pipeline_handle_is_valid(pipe_handle));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&dev, pipe_handle));

    uint32_t sw_w = TEST_DEV_ZERO_U32;
    uint32_t sw_h = TEST_DEV_ZERO_U32;
    TEST_CHECK_OK(ctx, rhi_device_acquire_swapchain_texture(&dev, &t_handle, &sw_w, &sw_h));
    TEST_CHECK_U32_EQ(ctx, sw_w, TEST_DEV_SWAPCHAIN_WIDTH);
    TEST_CHECK_U32_EQ(ctx, sw_h, TEST_DEV_SWAPCHAIN_HEIGHT);

    RhiFrameInfo frame_info = {0};
    TEST_CHECK_OK(ctx, rhi_device_begin_frame(&dev, &frame_info));
    TEST_CHECK_TRUE(ctx, frame_info.is_renderable);
    TEST_CHECK_OK(ctx, rhi_device_get_frame_info(&dev, &frame_info));
    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&dev, NULL));
    TEST_CHECK_OK(ctx, rhi_device_end_frame(&dev));
    TEST_CHECK_OK(ctx, rhi_device_wait_idle(&dev));

    uint32_t formats = TEST_DEV_ZERO_U32;
    TEST_CHECK_OK(ctx, rhi_device_get_supported_shader_formats(&dev, &formats));
    TEST_CHECK_U32_EQ(ctx, formats, (uint32_t)RHI_SHADER_FORMAT_SPIRV);

    TEST_CHECK_OK(ctx, rhi_device_destroy(&dev));
    TEST_CHECK_TRUE(ctx, state.call_count > TEST_DEV_CALL_COUNT_ZERO);
}

static void test_rhi_device_null_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, rhi_device_create_buffer(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy_buffer(NULL, RHI_BUFFER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_update_buffer(NULL, RHI_BUFFER_HANDLE_INVALID, TEST_DEV_ZERO_SIZE, NULL, TEST_DEV_ZERO_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_create_texture(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy_texture(NULL, RHI_TEXTURE_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_update_texture(NULL, RHI_TEXTURE_HANDLE_INVALID, TEST_DEV_ZERO_U32, TEST_DEV_ZERO_U32, TEST_DEV_ZERO_U32, TEST_DEV_ZERO_U32, TEST_DEV_ZERO_U32, TEST_DEV_ZERO_U32, NULL, TEST_DEV_ZERO_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_create_sampler(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy_sampler(NULL, RHI_SAMPLER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_create_shader(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy_shader(NULL, RHI_SHADER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_create_pipeline(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy_pipeline(NULL, RHI_PIPELINE_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_acquire_swapchain_texture(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_begin_frame(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_get_frame_info(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_submit_command_list(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_end_frame(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_wait_idle(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_get_supported_shader_formats(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc DEVICE_TEST_CASES[] = {
    { TEST_RHI_DEVICE_CASE_DISPATCH, test_rhi_device_dispatch_all },
    { TEST_RHI_DEVICE_CASE_GUARDS, test_rhi_device_null_guards }
};

void test_rhi_device_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RHI_DEVICE_SUITE_NAME;
    suite.cases = DEVICE_TEST_CASES;
    suite.case_count = sizeof(DEVICE_TEST_CASES) / sizeof(DEVICE_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
