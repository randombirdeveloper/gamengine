#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_BACKEND_FACTORY_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_BACKEND_FACTORY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_backend_factory_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct SdlGpuBackendFactoryConfig {
    const char *driver_name;
    const char *present_mode;
    uint32_t window_width;
    uint32_t window_height;
    bool debug_mode;
} SdlGpuBackendFactoryConfig;

ENGINE_NODISCARD EngineResult sdl_gpu_backend_factory_create(
    Allocator *allocator,
    const PlatformWindow *window,
    const SdlGpuBackendFactoryConfig *config,
    RhiDevice *out_device,
    void **out_backend_state);

EngineResult sdl_gpu_backend_factory_destroy(
    Allocator *allocator,
    void *backend_state);

#endif
