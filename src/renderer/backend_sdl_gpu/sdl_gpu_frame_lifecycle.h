#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_FRAME_LIFECYCLE_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_FRAME_LIFECYCLE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle_defs.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_swapchain.h"
#include "renderer/rhi/rhi_defs.h"

typedef struct SdlGpuFrameLifecycle {
    SDL_GPUFence *in_flight_fences[SDL_GPU_MAX_FRAMES_IN_FLIGHT];
    SDL_GPUCommandBuffer *active_cmd_buf;
    RhiFrameInfo active_frame_info;
    uint64_t frame_index;
    uint32_t current_slot;
    bool is_frame_active;
} SdlGpuFrameLifecycle;

void sdl_gpu_frame_lifecycle_init(SdlGpuFrameLifecycle *lc);

void sdl_gpu_frame_lifecycle_cleanup(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device);

ENGINE_NODISCARD EngineResult sdl_gpu_frame_lifecycle_begin(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device,
    SdlGpuSwapchain *swapchain,
    SdlGpuRetirementQueue *retirement,
    RhiFrameInfo *out_info);

ENGINE_NODISCARD EngineResult sdl_gpu_frame_lifecycle_get_info(
    const SdlGpuFrameLifecycle *lc,
    RhiFrameInfo *out_info);

ENGINE_NODISCARD EngineResult sdl_gpu_frame_lifecycle_end(
    SdlGpuFrameLifecycle *lc,
    SDL_GPUDevice *device,
    SdlGpuSwapchain *swapchain,
    SdlGpuRetirementQueue *retirement);

#endif
