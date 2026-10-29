#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_FORMAT_MAPPING_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_FORMAT_MAPPING_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/rhi/rhi_types.h"

ENGINE_NODISCARD EngineResult sdl_gpu_map_texture_format(RhiTextureFormat format, SDL_GPUTextureFormat *out_format);
ENGINE_NODISCARD EngineResult sdl_gpu_map_vertex_format(RhiVertexFormat format, SDL_GPUVertexElementFormat *out_format);
ENGINE_NODISCARD EngineResult sdl_gpu_map_primitive_topology(RhiPrimitiveTopology topology, SDL_GPUPrimitiveType *out_type);
ENGINE_NODISCARD EngineResult sdl_gpu_map_present_mode(const char *mode_name, SDL_GPUPresentMode *out_mode);

#endif
