#include "renderer/rhi/rhi_device.h"

EngineResult rhi_device_create_buffer(RhiDevice *device, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->create_buffer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->create_buffer(device->state, desc, out_handle);
}

EngineResult rhi_device_destroy_buffer(RhiDevice *device, RhiBufferHandle handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_buffer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_buffer(device->state, handle);
}

EngineResult rhi_device_update_buffer(RhiDevice *device, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    if (device == NULL || device->vtable == NULL || device->vtable->update_buffer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->update_buffer(device->state, handle, offset_bytes, data, size_bytes);
}

EngineResult rhi_device_create_texture(RhiDevice *device, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->create_texture == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->create_texture(device->state, desc, out_handle);
}

EngineResult rhi_device_destroy_texture(RhiDevice *device, RhiTextureHandle handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_texture == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_texture(device->state, handle);
}

EngineResult rhi_device_update_texture(
    RhiDevice *device,
    RhiTextureHandle handle,
    uint32_t mip_level,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    const void *pixels,
    size_t pitch_bytes)
{
    if (device == NULL || device->vtable == NULL || device->vtable->update_texture == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->update_texture(
        device->state,
        handle,
        mip_level,
        layer,
        x,
        y,
        width,
        height,
        pixels,
        pitch_bytes);
}

EngineResult rhi_device_create_sampler(RhiDevice *device, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->create_sampler == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->create_sampler(device->state, desc, out_handle);
}

EngineResult rhi_device_destroy_sampler(RhiDevice *device, RhiSamplerHandle handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_sampler == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_sampler(device->state, handle);
}

EngineResult rhi_device_create_shader(RhiDevice *device, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->create_shader == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->create_shader(device->state, desc, out_handle);
}

EngineResult rhi_device_destroy_shader(RhiDevice *device, RhiShaderHandle handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_shader == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_shader(device->state, handle);
}

EngineResult rhi_device_create_pipeline(RhiDevice *device, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->create_pipeline == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->create_pipeline(device->state, desc, out_handle);
}

EngineResult rhi_device_destroy_pipeline(RhiDevice *device, RhiPipelineHandle handle)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_pipeline == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_pipeline(device->state, handle);
}

EngineResult rhi_device_acquire_swapchain_texture(RhiDevice *device, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height)
{
    if (device == NULL || device->vtable == NULL || device->vtable->acquire_swapchain_texture == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->acquire_swapchain_texture(device->state, out_handle, out_width, out_height);
}

EngineResult rhi_device_begin_frame(RhiDevice *device, RhiFrameInfo *out_info)
{
    if (device == NULL || device->vtable == NULL || device->vtable->begin_frame == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->begin_frame(device->state, out_info);
}

EngineResult rhi_device_get_frame_info(RhiDevice *device, RhiFrameInfo *out_info)
{
    if (device == NULL || device->vtable == NULL || device->vtable->get_frame_info == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->get_frame_info(device->state, out_info);
}

EngineResult rhi_device_submit_command_list(RhiDevice *device, const RhiCmdList *cmd_list)
{
    if (device == NULL || device->vtable == NULL || device->vtable->submit_command_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->submit_command_list(device->state, cmd_list);
}

EngineResult rhi_device_end_frame(RhiDevice *device)
{
    if (device == NULL || device->vtable == NULL || device->vtable->end_frame == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->end_frame(device->state);
}

EngineResult rhi_device_wait_idle(RhiDevice *device)
{
    if (device == NULL || device->vtable == NULL || device->vtable->wait_idle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->wait_idle(device->state);
}

EngineResult rhi_device_get_supported_shader_formats(RhiDevice *device, uint32_t *out_formats)
{
    if (device == NULL || device->vtable == NULL || device->vtable->get_supported_shader_formats == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->get_supported_shader_formats(device->state, out_formats);
}

EngineResult rhi_device_destroy(RhiDevice *device)
{
    if (device == NULL || device->vtable == NULL || device->vtable->destroy_device == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->destroy_device(device->state);
}
