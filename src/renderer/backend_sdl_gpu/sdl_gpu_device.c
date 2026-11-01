#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_cmd_executor.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ring.h"

static EngineResult sdl_rhi_create_buffer(void *state, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_create_buffer(&dev->resources, desc, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_destroy_buffer(void *state, RhiBufferHandle handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_destroy_buffer(&dev->resources, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_update_buffer(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || !rhi_buffer_handle_is_valid(handle) || data == NULL || size_bytes == SDL_GPU_INDEX_ZERO || handle.slot_index >= SDL_GPU_BACKEND_MAX_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuBufferSlot *slot = &dev->resources.buffers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (offset_bytes + size_bytes > slot->desc.size_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return sdl_gpu_upload_ring_buffer(
        &dev->upload_ring, dev->device, dev->lifecycle.active_cmd_buf,
        &dev->retirement, slot->buffer, offset_bytes, data, size_bytes);
}

static EngineResult sdl_rhi_create_texture(void *state, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_create_texture(&dev->resources, desc, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_destroy_texture(void *state, RhiTextureHandle handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_destroy_texture(&dev->resources, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_update_texture(
    void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || !rhi_texture_handle_is_valid(handle) || pixels == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuTextureSlot *slot = &dev->resources.textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    return sdl_gpu_upload_ring_texture(
        &dev->upload_ring, dev->device, dev->lifecycle.active_cmd_buf,
        &dev->retirement, slot->texture, mip_level, layer, x, y, width, height, pixels, pitch_bytes);
}

static EngineResult sdl_rhi_create_sampler(void *state, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_create_sampler(&dev->resources, desc, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_destroy_sampler(void *state, RhiSamplerHandle handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_resources_destroy_sampler(&dev->resources, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_create_shader(void *state, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_pipeline_cache_create_shader(&dev->pipeline_cache, desc, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_destroy_shader(void *state, RhiShaderHandle handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_pipeline_cache_destroy_shader(&dev->pipeline_cache, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_create_pipeline(void *state, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_pipeline_cache_create_pipeline(&dev->pipeline_cache, desc, dev->swapchain.swapchain_format, out_handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_destroy_pipeline(void *state, RhiPipelineHandle handle)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    return (dev != NULL) ? sdl_gpu_pipeline_cache_destroy_pipeline(&dev->pipeline_cache, handle) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult sdl_rhi_acquire_swapchain_texture(void *state, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || out_handle == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_handle = (RhiTextureHandle){ SDL_GPU_SWAPCHAIN_SLOT, SDL_GPU_INITIAL_GENERATION };
    *out_width = dev->swapchain.width;
    *out_height = dev->swapchain.height;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl_rhi_begin_frame(void *state, RhiFrameInfo *out_info)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = sdl_gpu_frame_lifecycle_begin(&dev->lifecycle, dev->device, &dev->swapchain, &dev->retirement, out_info);
    if (res == ENGINE_RESULT_OK) {
        sdl_gpu_upload_ring_begin_frame(&dev->upload_ring, dev->lifecycle.current_slot);
    }
    return res;
}

static EngineResult sdl_rhi_get_frame_info(void *state, RhiFrameInfo *out_info)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return sdl_gpu_frame_lifecycle_get_info(&dev->lifecycle, out_info);
}

static EngineResult sdl_rhi_submit_command_list(void *state, const RhiCmdList *cmd_list)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->lifecycle.is_frame_active) {
        if (!dev->lifecycle.active_frame_info.is_renderable) {
            return ENGINE_RESULT_OK;
        }
        return sdl_gpu_cmd_executor_encode(dev->lifecycle.active_cmd_buf, &dev->resources, &dev->pipeline_cache, &dev->swapchain, cmd_list);
    }
    return sdl_gpu_cmd_executor_execute(dev->device, &dev->resources, &dev->pipeline_cache, &dev->swapchain, cmd_list);
}

static EngineResult sdl_rhi_end_frame(void *state)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return sdl_gpu_frame_lifecycle_end(&dev->lifecycle, dev->device, &dev->swapchain, &dev->retirement);
}

static EngineResult sdl_rhi_wait_idle(void *state)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->device != NULL && !SDL_WaitForGPUIdle(dev->device)) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl_rhi_get_supported_shader_formats(void *state, uint32_t *out_formats)
{
    if (state == NULL || out_formats == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_formats = RHI_SHADER_FORMAT_SPIRV | RHI_SHADER_FORMAT_DXIL | RHI_SHADER_FORMAT_MSL;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl_rhi_destroy_device_stub(void *state)
{
    return (state != NULL) ? sdl_gpu_device_cleanup((SdlGpuDevice *)state) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static const RhiDeviceVTable s_sdl_rhi_vtable = {
    .create_buffer = sdl_rhi_create_buffer, .destroy_buffer = sdl_rhi_destroy_buffer,
    .update_buffer = sdl_rhi_update_buffer, .create_texture = sdl_rhi_create_texture,
    .destroy_texture = sdl_rhi_destroy_texture, .update_texture = sdl_rhi_update_texture,
    .create_sampler = sdl_rhi_create_sampler, .destroy_sampler = sdl_rhi_destroy_sampler,
    .create_shader = sdl_rhi_create_shader, .destroy_shader = sdl_rhi_destroy_shader,
    .create_pipeline = sdl_rhi_create_pipeline, .destroy_pipeline = sdl_rhi_destroy_pipeline,
    .acquire_swapchain_texture = sdl_rhi_acquire_swapchain_texture,
    .begin_frame = sdl_rhi_begin_frame, .get_frame_info = sdl_rhi_get_frame_info,
    .submit_command_list = sdl_rhi_submit_command_list, .end_frame = sdl_rhi_end_frame,
    .wait_idle = sdl_rhi_wait_idle, .get_supported_shader_formats = sdl_rhi_get_supported_shader_formats,
    .destroy_device = sdl_rhi_destroy_device_stub
};

EngineResult sdl_gpu_device_init(
    SdlGpuDevice *gpu_dev,
    Allocator *allocator,
    SDL_Window *window,
    const SdlGpuDeviceConfig *config)
{
    if (gpu_dev == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(gpu_dev, SDL_GPU_BYTE_ZERO, sizeof(*gpu_dev));
    gpu_dev->allocator = allocator;
    gpu_dev->window = window;
    SDL_GPUDevice *dev = NULL;
    if (window != NULL) {
        SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL;
        const char *driver = (config != NULL) ? config->driver_name : NULL;
        bool debug = (config != NULL) ? config->debug_mode : false;
        dev = SDL_CreateGPUDevice(formats, debug, driver);
        if (dev == NULL) {
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
    }
    gpu_dev->device = dev;
    sdl_gpu_frame_lifecycle_init(&gpu_dev->lifecycle);
    sdl_gpu_retirement_init(&gpu_dev->retirement);
    sdl_gpu_upload_ring_init(&gpu_dev->upload_ring, dev, SDL_GPU_UPLOAD_RING_DEFAULT_SEGMENT_SIZE);
    EngineResult res_init = sdl_gpu_resources_init(&gpu_dev->resources, allocator, dev);
    if (res_init != ENGINE_RESULT_OK) {
        sdl_gpu_upload_ring_cleanup(&gpu_dev->upload_ring, dev);
        if (dev != NULL) { SDL_DestroyGPUDevice(dev); }
        return res_init;
    }
    sdl_gpu_resources_set_retirement(&gpu_dev->resources, &gpu_dev->retirement);
    EngineResult pc_init = sdl_gpu_pipeline_cache_init(&gpu_dev->pipeline_cache, allocator, dev);
    if (pc_init != ENGINE_RESULT_OK) {
        engine_result_ignore(sdl_gpu_resources_cleanup(&gpu_dev->resources));
        sdl_gpu_upload_ring_cleanup(&gpu_dev->upload_ring, dev);
        if (dev != NULL) { SDL_DestroyGPUDevice(dev); }
        return pc_init;
    }
    SdlGpuSwapchainConfig sc_cfg = {
        .present_mode = (config != NULL) ? config->present_mode : SDL_GPU_SWAPCHAIN_MODE_VSYNC,
        .width = (config != NULL) ? config->window_width : SDL_GPU_DEFAULT_WIDTH,
        .height = (config != NULL) ? config->window_height : SDL_GPU_DEFAULT_HEIGHT
    };
    EngineResult sc_res = sdl_gpu_swapchain_init(&gpu_dev->swapchain, dev, window, &sc_cfg);
    if (sc_res != ENGINE_RESULT_OK) {
        engine_result_ignore(sdl_gpu_pipeline_cache_cleanup(&gpu_dev->pipeline_cache));
        engine_result_ignore(sdl_gpu_resources_cleanup(&gpu_dev->resources));
        sdl_gpu_upload_ring_cleanup(&gpu_dev->upload_ring, dev);
        if (dev != NULL) { SDL_DestroyGPUDevice(dev); }
        return sc_res;
    }
    gpu_dev->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_device_cleanup(SdlGpuDevice *gpu_dev)
{
    if (gpu_dev == NULL) {
        return ENGINE_RESULT_OK;
    }
    sdl_gpu_frame_lifecycle_cleanup(&gpu_dev->lifecycle, gpu_dev->device);
    if (gpu_dev->device != NULL) {
        SDL_WaitForGPUIdle(gpu_dev->device);
    }
    sdl_gpu_upload_ring_cleanup(&gpu_dev->upload_ring, gpu_dev->device);
    sdl_gpu_retirement_flush_all(&gpu_dev->retirement, gpu_dev->device);
    engine_result_ignore(sdl_gpu_swapchain_cleanup(&gpu_dev->swapchain));
    engine_result_ignore(sdl_gpu_pipeline_cache_cleanup(&gpu_dev->pipeline_cache));
    engine_result_ignore(sdl_gpu_resources_cleanup(&gpu_dev->resources));
    if (gpu_dev->device != NULL) {
        SDL_DestroyGPUDevice(gpu_dev->device);
        gpu_dev->device = NULL;
    }
    memset(gpu_dev, SDL_GPU_BYTE_ZERO, sizeof(*gpu_dev));
    return ENGINE_RESULT_OK;
}

void sdl_gpu_device_get_rhi_device(SdlGpuDevice *gpu_dev, RhiDevice *out_device)
{
    if (out_device != NULL) {
        out_device->vtable = &s_sdl_rhi_vtable;
        out_device->state = gpu_dev;
    }
}
