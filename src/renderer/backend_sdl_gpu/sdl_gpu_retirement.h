#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_RETIREMENT_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_RETIREMENT_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement_defs.h"

typedef struct SdlGpuRetireItem {
    SdlGpuRetireType type;
    void *resource;
    SDL_GPUFence *fence;
} SdlGpuRetireItem;

typedef struct SdlGpuRetirementQueue {
    SdlGpuRetireItem items[SDL_GPU_MAX_RETIRED_ITEMS];
    uint32_t count;
} SdlGpuRetirementQueue;

void sdl_gpu_retirement_init(SdlGpuRetirementQueue *queue);

ENGINE_NODISCARD EngineResult sdl_gpu_retirement_push(
    SdlGpuRetirementQueue *queue,
    SdlGpuRetireType type,
    void *resource,
    SDL_GPUFence *fence);

void sdl_gpu_retirement_attach_fence_to_pending(
    SdlGpuRetirementQueue *queue,
    SDL_GPUFence *fence);

void sdl_gpu_retirement_poll(
    SdlGpuRetirementQueue *queue,
    SDL_GPUDevice *device);

void sdl_gpu_retirement_flush_all(
    SdlGpuRetirementQueue *queue,
    SDL_GPUDevice *device);

#endif
