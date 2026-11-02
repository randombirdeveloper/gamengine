#ifndef RENDERER_SDL_GPU_UPLOAD_OPS_H
#define RENDERER_SDL_GPU_UPLOAD_OPS_H
#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"
ENGINE_NODISCARD EngineResult sdl_gpu_update_buffer(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes);
ENGINE_NODISCARD EngineResult sdl_gpu_update_texture(void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes);
#endif
