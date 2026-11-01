#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_SWAPCHAIN_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_SWAPCHAIN_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"

typedef struct SdlGpuSwapchainConfig {
    const char *present_mode;
    uint32_t width;
    uint32_t height;
} SdlGpuSwapchainConfig;

typedef struct SdlGpuSwapchain {
    SDL_GPUDevice *device;
    SDL_Window *window;
    SDL_GPUTexture *swapchain_texture;
    SDL_GPUTextureFormat swapchain_format;
    SDL_GPUPresentMode present_mode;
    RhiPresentMode effective_present_mode;
    uint32_t width;
    uint32_t height;
    bool is_claimed;
} SdlGpuSwapchain;

ENGINE_NODISCARD EngineResult sdl_gpu_swapchain_init(
    SdlGpuSwapchain *swapchain,
    SDL_GPUDevice *device,
    SDL_Window *window,
    const SdlGpuSwapchainConfig *config);

EngineResult sdl_gpu_swapchain_cleanup(SdlGpuSwapchain *swapchain);

ENGINE_NODISCARD EngineResult sdl_gpu_swapchain_set_parameters(
    SdlGpuSwapchain *swapchain,
    uint32_t width,
    uint32_t height,
    const char *present_mode_name);

ENGINE_NODISCARD EngineResult sdl_gpu_swapchain_acquire_texture(
    SdlGpuSwapchain *swapchain,
    SDL_GPUCommandBuffer *cmd_buf,
    SDL_GPUTexture **out_texture,
    uint32_t *out_width,
    uint32_t *out_height);

#endif
