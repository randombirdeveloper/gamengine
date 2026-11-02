#include "renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle.h"
#include <string.h>

void sdl_gpu_frame_lifecycle_init(SdlGpuFrameLifecycle *lc)
{
    if (lc == NULL) {
        return;
    }
    memset(lc, SDL_GPU_FRAME_SLOT_ZERO, sizeof(*lc));
}

void sdl_gpu_frame_lifecycle_cleanup(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device)
{
    if (lc == NULL) {
        return;
    }
    for (uint32_t i = SDL_GPU_FRAME_SLOT_ZERO; i < SDL_GPU_MAX_FRAMES_IN_FLIGHT; i += SDL_GPU_FRAME_SLOT_ONE) {
        if (lc->in_flight_fences[i] != NULL) {
            if (device != NULL) {
                SDL_ReleaseGPUFence(device, lc->in_flight_fences[i]);
            }
            lc->in_flight_fences[i] = NULL;
        }
    }
    memset(lc, SDL_GPU_FRAME_SLOT_ZERO, sizeof(*lc));
}

EngineResult sdl_gpu_frame_lifecycle_begin(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device,
    SdlGpuSwapchain *swapchain,
    SdlGpuRetirementQueue *retirement,
    RhiFrameInfo *out_info)
{
    if (lc == NULL || out_info == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (lc->is_frame_active) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    sdl_gpu_retirement_poll(retirement, device);
    if (lc->in_flight_fences[lc->current_slot] != NULL) {
        if (device != NULL) {
            SDL_GPUFence *fence = lc->in_flight_fences[lc->current_slot];
            SDL_WaitForGPUFences(device, true, &fence, SDL_GPU_FENCE_WAIT_COUNT_ONE);
            sdl_gpu_retirement_poll(retirement, device);
            SDL_ReleaseGPUFence(device, fence);
        }
        lc->in_flight_fences[lc->current_slot] = NULL;
        sdl_gpu_retirement_poll(retirement, device);
    }
    if (device != NULL) {
        lc->active_cmd_buf = SDL_AcquireGPUCommandBuffer(device);
        if (lc->active_cmd_buf == NULL) {
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
    } else {
        lc->active_cmd_buf = NULL;
    }
    if (swapchain != NULL && swapchain->is_claimed && swapchain->window != NULL && lc->active_cmd_buf != NULL) {
        Uint32 w = SDL_GPU_FRAME_DIM_ZERO;
        Uint32 h = SDL_GPU_FRAME_DIM_ZERO;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(lc->active_cmd_buf, swapchain->window, &swapchain->swapchain_texture, &w, &h)) {
            SDL_CancelGPUCommandBuffer(lc->active_cmd_buf);
            lc->active_cmd_buf = NULL;
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
        swapchain->width = w;
        swapchain->height = h;
        bool renderable = (swapchain->swapchain_texture != NULL && w > SDL_GPU_FRAME_DIM_ZERO && h > SDL_GPU_FRAME_DIM_ZERO);
        lc->active_frame_info = (RhiFrameInfo){
            .width = w, .height = h,
            .frame_index = lc->frame_index,
            .present_mode = swapchain->effective_present_mode,
            .is_renderable = renderable
        };
    } else {
        uint32_t w = (swapchain != NULL) ? swapchain->width : SDL_GPU_FRAME_DIM_ZERO;
        uint32_t h = (swapchain != NULL) ? swapchain->height : SDL_GPU_FRAME_DIM_ZERO;
        RhiPresentMode pm = (swapchain != NULL) ? swapchain->effective_present_mode : RHI_PRESENT_MODE_VSYNC;
        lc->active_frame_info = (RhiFrameInfo){
            .width = w, .height = h,
            .frame_index = lc->frame_index,
            .present_mode = pm,
            .is_renderable = true
        };
    }
    lc->is_frame_active = true;
    *out_info = lc->active_frame_info;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_frame_lifecycle_get_info(
    const SdlGpuFrameLifecycle *lc,
    RhiFrameInfo *out_info)
{
    if (lc == NULL || out_info == NULL || !lc->is_frame_active) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_info = lc->active_frame_info;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_frame_lifecycle_end(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device,
    SdlGpuSwapchain *swapchain,
    SdlGpuRetirementQueue *retirement)
{
    (void)device;
    if (lc == NULL || !lc->is_frame_active) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (lc->active_cmd_buf != NULL) {
        SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(lc->active_cmd_buf);
        lc->active_cmd_buf = NULL;
        if (fence == NULL) {
            lc->is_frame_active = false;
            return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
        }
        sdl_gpu_retirement_attach_fence_to_pending(retirement, fence);
        lc->in_flight_fences[lc->current_slot] = fence;
        lc->current_slot = (lc->current_slot + SDL_GPU_FRAME_SLOT_STEP) % SDL_GPU_MAX_FRAMES_IN_FLIGHT;
    }
    lc->frame_index += SDL_GPU_FRAME_INDEX_STEP;
    lc->is_frame_active = false;
    if (swapchain != NULL) {
        swapchain->swapchain_texture = NULL;
    }
    return ENGINE_RESULT_OK;
}
