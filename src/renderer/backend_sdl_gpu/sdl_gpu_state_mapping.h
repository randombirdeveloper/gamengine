#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_STATE_MAPPING_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_STATE_MAPPING_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/rhi/rhi_types.h"

ENGINE_NODISCARD EngineResult sdl_gpu_map_cull_mode(RhiCullMode cull, SDL_GPUCullMode *out_cull);
ENGINE_NODISCARD EngineResult sdl_gpu_map_fill_mode(RhiFillMode fill, SDL_GPUFillMode *out_fill);
ENGINE_NODISCARD EngineResult sdl_gpu_map_compare_op(RhiCompareOp op, SDL_GPUCompareOp *out_op);
ENGINE_NODISCARD EngineResult sdl_gpu_map_blend_factor(RhiBlendFactor factor, SDL_GPUBlendFactor *out_factor);
ENGINE_NODISCARD EngineResult sdl_gpu_map_blend_op(RhiBlendOp op, SDL_GPUBlendOp *out_op);
ENGINE_NODISCARD EngineResult sdl_gpu_map_filter(RhiFilterMode filter, SDL_GPUFilter *out_filter);
ENGINE_NODISCARD EngineResult sdl_gpu_map_address_mode(RhiSamplerAddressMode mode, SDL_GPUSamplerAddressMode *out_mode);
ENGINE_NODISCARD EngineResult sdl_gpu_map_load_op(RhiLoadOp op, SDL_GPULoadOp *out_op);
ENGINE_NODISCARD EngineResult sdl_gpu_map_store_op(RhiStoreOp op, SDL_GPUStoreOp *out_op);

#endif
