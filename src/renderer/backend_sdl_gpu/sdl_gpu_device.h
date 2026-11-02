#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_DEVICE_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_DEVICE_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_resources.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_swapchain.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ring.h"
#include "renderer/rhi/rhi_device.h"

typedef struct SdlGpuDeviceConfig {
    const char *driver_name;
    const char *present_mode;
    uint32_t window_width;
    uint32_t window_height;
    bool debug_mode;
    SDL_GPUShaderFormat shader_formats;
    uint32_t upload_segment_bytes;
} SdlGpuDeviceConfig;

typedef struct SdlGpuDevice {
    Allocator *allocator;
    SDL_GPUDevice *device;
    SDL_Window *window;
    SdlGpuResources resources;
    SdlGpuPipelineCache pipeline_cache;
    SdlGpuSwapchain swapchain;
    SdlGpuFrameLifecycle lifecycle;
    SdlGpuRetirementQueue retirement;
    SdlGpuUploadRing upload_ring;
    bool is_initialized;
} SdlGpuDevice;

ENGINE_NODISCARD EngineResult sdl_gpu_device_init(
    SdlGpuDevice *gpu_dev,
    Allocator *allocator,
    SDL_Window *window,
    const SdlGpuDeviceConfig *config);

EngineResult sdl_gpu_device_cleanup(SdlGpuDevice *gpu_dev);

void sdl_gpu_device_get_rhi_device(SdlGpuDevice *gpu_dev, RhiDevice *out_device);

#endif
