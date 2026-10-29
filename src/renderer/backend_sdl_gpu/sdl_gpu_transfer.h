#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_TRANSFER_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_TRANSFER_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_transfer_defs.h"

ENGINE_NODISCARD EngineResult sdl_gpu_transfer_buffer_upload(
    SDL_GPUDevice *device,
    SDL_GPUBuffer *dst_buffer,
    size_t dst_offset_bytes,
    const void *data,
    size_t size_bytes);

ENGINE_NODISCARD EngineResult sdl_gpu_transfer_texture_upload(
    SDL_GPUDevice *device,
    SDL_GPUTexture *dst_texture,
    uint32_t mip_level,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    const void *pixels,
    size_t pitch_bytes);

#endif
