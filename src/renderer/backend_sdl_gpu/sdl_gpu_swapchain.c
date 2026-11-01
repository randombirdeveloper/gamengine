#include "renderer/backend_sdl_gpu/sdl_gpu_swapchain.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h"

static RhiPresentMode rhi_present_mode_from_sdl(SDL_GPUPresentMode pmode)
{
    if (pmode == SDL_GPU_PRESENTMODE_MAILBOX) {
        return RHI_PRESENT_MODE_MAILBOX;
    }
    if (pmode == SDL_GPU_PRESENTMODE_IMMEDIATE) {
        return RHI_PRESENT_MODE_IMMEDIATE;
    }
    return RHI_PRESENT_MODE_VSYNC;
}

EngineResult sdl_gpu_swapchain_init(
    SdlGpuSwapchain *swapchain,
    SDL_GPUDevice *device,
    SDL_Window *window,
    const SdlGpuSwapchainConfig *config)
{
    if (swapchain == NULL || config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(swapchain, SDL_GPU_BYTE_ZERO, sizeof(*swapchain));
    swapchain->device = device;
    swapchain->window = window;
    swapchain->width = config->width;
    swapchain->height = config->height;
    SDL_GPUPresentMode pmode = SDL_GPU_PRESENTMODE_VSYNC;
    if (config->present_mode != NULL) {
        EngineResult pm_res = sdl_gpu_map_present_mode(config->present_mode, &pmode);
        if (pm_res != ENGINE_RESULT_OK) {
            return pm_res;
        }
    }
    if (device != NULL && window != NULL) {
        if (!SDL_ClaimWindowForGPUDevice(device, window)) {
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
        swapchain->is_claimed = true;
        if (!SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, pmode)) {
            if (pmode != SDL_GPU_PRESENTMODE_VSYNC) {
                pmode = SDL_GPU_PRESENTMODE_VSYNC;
                if (!SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, pmode)) {
                    SDL_ReleaseWindowFromGPUDevice(device, window);
                    swapchain->is_claimed = false;
                    return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                }
            } else {
                SDL_ReleaseWindowFromGPUDevice(device, window);
                swapchain->is_claimed = false;
                return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
            }
        }
        swapchain->present_mode = pmode;
        swapchain->effective_present_mode = rhi_present_mode_from_sdl(pmode);
        swapchain->swapchain_format = SDL_GetGPUSwapchainTextureFormat(device, window);
    } else {
        swapchain->present_mode = pmode;
        swapchain->effective_present_mode = rhi_present_mode_from_sdl(pmode);
        swapchain->swapchain_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        swapchain->is_claimed = false;
    }
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_swapchain_cleanup(SdlGpuSwapchain *swapchain)
{
    if (swapchain == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (swapchain->is_claimed && swapchain->device != NULL && swapchain->window != NULL) {
        SDL_ReleaseWindowFromGPUDevice(swapchain->device, swapchain->window);
    }
    memset(swapchain, SDL_GPU_BYTE_ZERO, sizeof(*swapchain));
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_swapchain_set_parameters(
    SdlGpuSwapchain *swapchain,
    uint32_t width,
    uint32_t height,
    const char *present_mode_name)
{
    if (swapchain == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    swapchain->width = width;
    swapchain->height = height;
    if (present_mode_name != NULL) {
        SDL_GPUPresentMode pmode = SDL_GPU_PRESENTMODE_VSYNC;
        EngineResult res = sdl_gpu_map_present_mode(present_mode_name, &pmode);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
        if (swapchain->is_claimed && swapchain->device != NULL && swapchain->window != NULL) {
            if (!SDL_SetGPUSwapchainParameters(swapchain->device, swapchain->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, pmode)) {
                if (pmode != SDL_GPU_PRESENTMODE_VSYNC) {
                    pmode = SDL_GPU_PRESENTMODE_VSYNC;
                    if (!SDL_SetGPUSwapchainParameters(swapchain->device, swapchain->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, pmode)) {
                        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                    }
                } else {
                    return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                }
            }
        }
        swapchain->present_mode = pmode;
        swapchain->effective_present_mode = rhi_present_mode_from_sdl(pmode);
    }
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_swapchain_acquire_texture(
    SdlGpuSwapchain *swapchain,
    SDL_GPUCommandBuffer *cmd_buf,
    SDL_GPUTexture **out_texture,
    uint32_t *out_width,
    uint32_t *out_height)
{
    if (swapchain == NULL || out_texture == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (swapchain->device != NULL && swapchain->window != NULL && cmd_buf != NULL) {
        Uint32 w = SDL_GPU_COUNT_ZERO;
        Uint32 h = SDL_GPU_COUNT_ZERO;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd_buf, swapchain->window, out_texture, &w, &h)) {
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
        *out_width = w;
        *out_height = h;
        swapchain->swapchain_texture = *out_texture;
        return ENGINE_RESULT_OK;
    }
    *out_texture = NULL;
    swapchain->swapchain_texture = NULL;
    *out_width = swapchain->width;
    *out_height = swapchain->height;
    return ENGINE_RESULT_OK;
}
