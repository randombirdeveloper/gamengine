#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include <string.h>

static EngineResult mock_rhi_create_buffer(void *state, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dev->fail_buffer_alloc ? ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE : mock_resource_pool_create_buffer(&dev->pool, desc, out_handle);
}

static EngineResult mock_rhi_destroy_buffer(void *state, RhiBufferHandle handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_destroy_buffer(&dev->pool, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_update_buffer(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_update_buffer(&dev->pool, handle, offset_bytes, data, size_bytes) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_create_texture(void *state, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dev->fail_texture_alloc ? ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE : mock_resource_pool_create_texture(&dev->pool, desc, out_handle);
}

static EngineResult mock_rhi_destroy_texture(void *state, RhiTextureHandle handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_destroy_texture(&dev->pool, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_update_texture(
    void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes)
{
    (void)mip_level; (void)layer; (void)x; (void)y; (void)width; (void)height; (void)pitch_bytes;
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || pixels == NULL || handle.slot_index >= MOCK_RHI_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dev->pool.textures[handle.slot_index].is_active ||
        dev->pool.textures[handle.slot_index].generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_create_sampler(void *state, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_create_sampler(&dev->pool, desc, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_destroy_sampler(void *state, RhiSamplerHandle handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_destroy_sampler(&dev->pool, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_create_shader(void *state, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dev->fail_shader_alloc ? ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE : mock_resource_pool_create_shader(&dev->pool, desc, out_handle);
}

static EngineResult mock_rhi_destroy_shader(void *state, RhiShaderHandle handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_destroy_shader(&dev->pool, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_create_pipeline(void *state, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dev->fail_pipeline_alloc ? ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE : mock_resource_pool_create_pipeline(&dev->pool, desc, out_handle);
}

static EngineResult mock_rhi_destroy_pipeline(void *state, RhiPipelineHandle handle)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    return (dev != NULL) ? mock_resource_pool_destroy_pipeline(&dev->pool, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_rhi_acquire_swapchain_texture(void *state, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || out_handle == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_handle = dev->swapchain_texture;
    *out_width = dev->swapchain_width;
    *out_height = dev->swapchain_height;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_begin_frame(void *state, RhiFrameInfo *out_info)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->fail_acquire) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    if (dev->simulate_minimized) {
        dev->current_frame_info = (RhiFrameInfo){
            .width = MOCK_RHI_COUNT_ZERO, .height = MOCK_RHI_COUNT_ZERO, .frame_index = dev->current_frame_index,
            .present_mode = RHI_PRESENT_MODE_VSYNC, .is_renderable = false
        };
    } else {
        dev->current_frame_info = (RhiFrameInfo){
            .width = dev->swapchain_width, .height = dev->swapchain_height,
            .frame_index = dev->current_frame_index,
            .present_mode = RHI_PRESENT_MODE_VSYNC, .is_renderable = true
        };
    }
    dev->is_frame_active = true;
    *out_info = dev->current_frame_info;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_get_frame_info(void *state, RhiFrameInfo *out_info)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || out_info == NULL || !dev->is_frame_active) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_info = dev->current_frame_info;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_submit_command_list(void *state, const RhiCmdList *cmd_list)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->fail_submit) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    if (dev->is_frame_active && !dev->current_frame_info.is_renderable) {
        return ENGINE_RESULT_OK;
    }
    return mock_rhi_recorder_record_command_list(&dev->recorder, cmd_list);
}

static EngineResult mock_rhi_end_frame(void *state)
{
    MockRhiDevice *dev = (MockRhiDevice *)state;
    if (dev == NULL || !dev->is_frame_active) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dev->current_frame_index++;
    dev->is_frame_active = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_wait_idle(void *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_get_supported_shader_formats(void *state, uint32_t *out_formats)
{
    if (state == NULL || out_formats == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_formats = RHI_SHADER_FORMAT_SPIRV | RHI_SHADER_FORMAT_DXIL | RHI_SHADER_FORMAT_MSL;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_rhi_destroy_device_stub(void *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

static const RhiDeviceVTable s_mock_rhi_vtable = {
    .create_buffer = mock_rhi_create_buffer, .destroy_buffer = mock_rhi_destroy_buffer,
    .update_buffer = mock_rhi_update_buffer, .create_texture = mock_rhi_create_texture,
    .destroy_texture = mock_rhi_destroy_texture, .update_texture = mock_rhi_update_texture,
    .create_sampler = mock_rhi_create_sampler, .destroy_sampler = mock_rhi_destroy_sampler,
    .create_shader = mock_rhi_create_shader, .destroy_shader = mock_rhi_destroy_shader,
    .create_pipeline = mock_rhi_create_pipeline, .destroy_pipeline = mock_rhi_destroy_pipeline,
    .acquire_swapchain_texture = mock_rhi_acquire_swapchain_texture,
    .begin_frame = mock_rhi_begin_frame, .get_frame_info = mock_rhi_get_frame_info,
    .submit_command_list = mock_rhi_submit_command_list, .end_frame = mock_rhi_end_frame,
    .wait_idle = mock_rhi_wait_idle, .get_supported_shader_formats = mock_rhi_get_supported_shader_formats,
    .destroy_device = mock_rhi_destroy_device_stub
};

EngineResult mock_rhi_device_init(MockRhiDevice *mock_dev, Allocator *allocator)
{
    if (mock_dev == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mock_dev, MOCK_RHI_BYTE_ZERO, sizeof(*mock_dev));
    mock_dev->allocator = allocator;
    mock_dev->swapchain_width = MOCK_RHI_SWAPCHAIN_WIDTH;
    mock_dev->swapchain_height = MOCK_RHI_SWAPCHAIN_HEIGHT;
    EngineResult pres = mock_resource_pool_init(&mock_dev->pool, allocator);
    if (pres != ENGINE_RESULT_OK) {
        return pres;
    }
    EngineResult rres = mock_rhi_recorder_init(&mock_dev->recorder, allocator, MOCK_RHI_MAX_COMMANDS);
    if (rres != ENGINE_RESULT_OK) {
        engine_result_ignore(mock_resource_pool_cleanup(&mock_dev->pool));
        return rres;
    }
    RhiTextureDesc sw_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = MOCK_RHI_SWAPCHAIN_WIDTH, .height = MOCK_RHI_SWAPCHAIN_HEIGHT,
        .layer_count = MOCK_RHI_COUNT_ONE, .mip_levels = MOCK_RHI_COUNT_ONE,
        .sample_count = MOCK_RHI_COUNT_ONE, .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    EngineResult sw_res = mock_resource_pool_create_texture(&mock_dev->pool, &sw_desc, &mock_dev->swapchain_texture);
    if (sw_res != ENGINE_RESULT_OK) {
        engine_result_ignore(mock_rhi_recorder_cleanup(&mock_dev->recorder));
        engine_result_ignore(mock_resource_pool_cleanup(&mock_dev->pool));
        return sw_res;
    }
    return ENGINE_RESULT_OK;
}

uint32_t mock_rhi_device_get_total_active_resources(const MockRhiDevice *mock_dev)
{
    if (mock_dev == NULL) {
        return MOCK_RHI_COUNT_ZERO;
    }
    uint32_t count = mock_resource_pool_active_count(&mock_dev->pool);
    if (count >= MOCK_RHI_COUNT_ONE) {
        return count - MOCK_RHI_COUNT_ONE;
    }
    return MOCK_RHI_COUNT_ZERO;
}

EngineResult mock_rhi_device_cleanup(MockRhiDevice *mock_dev)
{
    if (mock_dev == NULL) {
        return ENGINE_RESULT_OK;
    }
    uint32_t leaked_user_resources = mock_rhi_device_get_total_active_resources(mock_dev);
    engine_result_ignore(mock_resource_pool_destroy_texture(&mock_dev->pool, mock_dev->swapchain_texture));
    engine_result_ignore(mock_resource_pool_cleanup(&mock_dev->pool));
    engine_result_ignore(mock_rhi_recorder_cleanup(&mock_dev->recorder));
    memset(mock_dev, MOCK_RHI_BYTE_ZERO, sizeof(*mock_dev));
    if (leaked_user_resources > MOCK_RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    return ENGINE_RESULT_OK;
}

void mock_rhi_device_get_rhi_device(MockRhiDevice *mock_dev, RhiDevice *out_device)
{
    if (out_device != NULL) {
        out_device->vtable = &s_mock_rhi_vtable;
        out_device->state = mock_dev;
    }
}

EngineResult mock_rhi_device_get_recorder(MockRhiDevice *mock_dev, MockRhiRecorder **out_recorder)
{
    if (mock_dev == NULL || out_recorder == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_recorder = &mock_dev->recorder;
    return ENGINE_RESULT_OK;
}
