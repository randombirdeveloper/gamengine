#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_CMD_EXECUTOR_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_CMD_EXECUTOR_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_cmd_executor_defs.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_resources.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_swapchain.h"
#include "renderer/rhi/rhi_cmd_list.h"

ENGINE_NODISCARD EngineResult sdl_gpu_cmd_executor_execute(
    SDL_GPUDevice *device,
    SdlGpuResources *resources,
    SdlGpuPipelineCache *pipeline_cache,
    SdlGpuSwapchain *swapchain,
    const RhiCmdList *cmd_list);

ENGINE_NODISCARD EngineResult sdl_gpu_cmd_executor_encode(
    SDL_GPUCommandBuffer *cb,
    SdlGpuResources *resources,
    SdlGpuPipelineCache *pipeline_cache,
    SdlGpuSwapchain *swapchain,
    const RhiCmdList *cmd_list);

#endif
