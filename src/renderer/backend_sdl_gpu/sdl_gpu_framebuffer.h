#ifndef RENDERER_SDL_GPU_FRAMEBUFFER_H
#define RENDERER_SDL_GPU_FRAMEBUFFER_H

#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"

typedef struct SdlGpuFramebuffer SdlGpuFramebuffer;

ENGINE_NODISCARD EngineResult sdl_gpu_framebuffer_create(
    Allocator *allocator, void *native_window, bool vsync, SdlGpuFramebuffer **out_presenter);
ENGINE_NODISCARD EngineResult sdl_gpu_framebuffer_present(
    SdlGpuFramebuffer *presenter, const uint32_t *pixels, uint32_t width, uint32_t height);
EngineResult sdl_gpu_framebuffer_destroy(SdlGpuFramebuffer *presenter);
RhiDevice *sdl_gpu_framebuffer_device(SdlGpuFramebuffer *presenter);

#endif
