#include "renderer/backend_sdl_gpu/sdl_gpu_framebuffer.h"
#include <SDL3/SDL.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_framebuffer_defs.h"

struct SdlGpuFramebuffer {
    Allocator *allocator;
    SdlGpuDevice backend;
    RhiDevice rhi;
    RhiTextureHandle texture;
    uint32_t width;
    uint32_t height;
};

RhiDevice *sdl_gpu_framebuffer_device(SdlGpuFramebuffer *presenter)
{
    return presenter != NULL ? &presenter->rhi : NULL;
}

EngineResult sdl_gpu_framebuffer_create(
    Allocator *allocator, void *native_window, bool vsync, SdlGpuFramebuffer **out_presenter)
{
    if (out_presenter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_presenter = NULL;
    if (allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuFramebuffer *presenter = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(*presenter), _Alignof(SdlGpuFramebuffer), (void **)&presenter);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    presenter->allocator = allocator;
    presenter->texture = RHI_TEXTURE_HANDLE_INVALID;
    SdlGpuDeviceConfig config = {0};
    config.shader_formats = SDL_GPU_SHADERFORMAT_SPIRV;
    if (native_window != NULL) {
        int width = SDL_GPU_BYTE_ZERO;
        int height = SDL_GPU_BYTE_ZERO;
        if (!SDL_GetWindowSizeInPixels((SDL_Window *)native_window, &width, &height) ||
            width <= SDL_GPU_BYTE_ZERO || height <= SDL_GPU_BYTE_ZERO ||
            (uint64_t)width * (uint64_t)height > UINT32_MAX / sizeof(uint32_t)) {
            engine_result_ignore(allocator_free(allocator, presenter, sizeof(*presenter)));
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        config.upload_segment_bytes = (uint32_t)((uint64_t)width * (uint64_t)height * sizeof(uint32_t));
    }
    config.present_mode = vsync ? SDL_GPU_SWAPCHAIN_MODE_VSYNC : SDL_GPU_SWAPCHAIN_MODE_IMMEDIATE;
    status = sdl_gpu_device_init(&presenter->backend, allocator, (SDL_Window *)native_window, &config);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, presenter, sizeof(*presenter)));
        return status;
    }
    sdl_gpu_device_get_rhi_device(&presenter->backend, &presenter->rhi);
    if (presenter->backend.device != NULL &&
        !SDL_SetGPUAllowedFramesInFlight(presenter->backend.device, GPU_FRAMEBUFFER_FRAMES_IN_FLIGHT)) {
        engine_result_ignore(sdl_gpu_framebuffer_destroy(presenter));
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    *out_presenter = presenter;
    return ENGINE_RESULT_OK;
}

static EngineResult resize_texture(SdlGpuFramebuffer *presenter, uint32_t width, uint32_t height)
{
    if (presenter->width == width && presenter->height == height) {
        return ENGINE_RESULT_OK;
    }
    RhiTextureDesc desc = {0};
    desc.dimension = RHI_TEXTURE_DIMENSION_2D;
    desc.format = RHI_TEXTURE_FORMAT_BGRA8_UNORM;
    desc.usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET;
    desc.width = width;
    desc.height = height;
    desc.layer_count = RHI_COUNT_ONE;
    desc.mip_levels = RHI_COUNT_ONE;
    desc.sample_count = RHI_COUNT_ONE;
    RhiTextureHandle replacement = RHI_TEXTURE_HANDLE_INVALID;
    EngineResult status = rhi_device_create_texture(&presenter->rhi, &desc, &replacement);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (rhi_texture_handle_is_valid(presenter->texture)) {
        engine_result_ignore(rhi_device_destroy_texture(&presenter->rhi, presenter->texture));
    }
    presenter->texture = replacement;
    presenter->width = width;
    presenter->height = height;
    return ENGINE_RESULT_OK;
}

static void blit_to_swapchain(SdlGpuFramebuffer *presenter, const RhiFrameInfo *frame)
{
    SdlGpuDevice *backend = &presenter->backend;
    if (backend->device == NULL) {
        return;
    }
    SDL_GPUBlitInfo blit = {0};
    blit.source.texture = backend->resources.textures[presenter->texture.slot_index].texture;
    blit.source.w = presenter->width;
    blit.source.h = presenter->height;
    blit.destination.texture = backend->swapchain.swapchain_texture;
    blit.destination.w = frame->width;
    blit.destination.h = frame->height;
    blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
    blit.filter = SDL_GPU_FILTER_LINEAR;
    SDL_BlitGPUTexture(backend->lifecycle.active_cmd_buf, &blit);
}

EngineResult sdl_gpu_framebuffer_present(
    SdlGpuFramebuffer *presenter, const uint32_t *pixels, uint32_t width, uint32_t height)
{
    if (presenter == NULL || pixels == NULL || width == RHI_COUNT_ZERO || height == RHI_COUNT_ZERO ||
        width > GPU_FRAMEBUFFER_MAX_DIMENSION || height > GPU_FRAMEBUFFER_MAX_DIMENSION ||
        (size_t)width > SIZE_MAX / sizeof(*pixels) / height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = resize_texture(presenter, width, height);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    RhiFrameInfo frame = {0};
    status = rhi_device_begin_frame(&presenter->rhi, &frame);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (frame.is_renderable) {
        status = rhi_device_update_texture(&presenter->rhi, presenter->texture,
            RHI_INDEX_ZERO, RHI_INDEX_ZERO, RHI_INDEX_ZERO, RHI_INDEX_ZERO,
            width, height, pixels, (size_t)width * sizeof(*pixels));
        if (status == ENGINE_RESULT_OK) {
            blit_to_swapchain(presenter, &frame);
        }
    }
    EngineResult end_status = rhi_device_end_frame(&presenter->rhi);
    return status == ENGINE_RESULT_OK ? end_status : status;
}

EngineResult sdl_gpu_framebuffer_destroy(SdlGpuFramebuffer *presenter)
{
    if (presenter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = presenter->allocator;
    EngineResult status = sdl_gpu_device_cleanup(&presenter->backend);
    EngineResult free_status = allocator_free(allocator, presenter, sizeof(*presenter));
    return status == ENGINE_RESULT_OK ? free_status : status;
}
