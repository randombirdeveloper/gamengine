#ifndef RENDERER_SDL_GPU_READBACK_H
#define RENDERER_SDL_GPU_READBACK_H
#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"
ENGINE_NODISCARD EngineResult sdl_gpu_read_texture(void *state, RhiTextureHandle texture, void *out_pixels, size_t capacity_bytes);
#endif
