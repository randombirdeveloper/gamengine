#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_PIPELINE_CACHE_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_PIPELINE_CACHE_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "memory/allocator.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/rhi/rhi_types.h"

typedef struct SdlGpuShaderSlot {
    SDL_GPUShader *shader;
    RhiShaderDesc desc;
    uint32_t generation;
    bool is_active;
} SdlGpuShaderSlot;

typedef struct SdlGpuPipelineSlot {
    SDL_GPUGraphicsPipeline *pipeline;
    RhiGraphicsPipelineDesc desc;
    uint32_t generation;
    bool is_active;
} SdlGpuPipelineSlot;

typedef struct SdlGpuPipelineCache {
    Allocator *allocator;
    SDL_GPUDevice *device;
    SdlGpuShaderSlot shaders[SDL_GPU_BACKEND_MAX_SHADERS];
    SdlGpuPipelineSlot pipelines[SDL_GPU_BACKEND_MAX_PIPELINES];
    uint32_t active_shader_count;
    uint32_t active_pipeline_count;
} SdlGpuPipelineCache;

ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_cache_init(SdlGpuPipelineCache *cache, Allocator *allocator, SDL_GPUDevice *device);
EngineResult sdl_gpu_pipeline_cache_cleanup(SdlGpuPipelineCache *cache);

ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_cache_create_shader(SdlGpuPipelineCache *cache, const RhiShaderDesc *desc, RhiShaderHandle *out_handle);
ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_cache_destroy_shader(SdlGpuPipelineCache *cache, RhiShaderHandle handle);

ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_cache_create_pipeline(SdlGpuPipelineCache *cache, const RhiGraphicsPipelineDesc *desc, SDL_GPUTextureFormat default_color_format, RhiPipelineHandle *out_handle);
ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_cache_destroy_pipeline(SdlGpuPipelineCache *cache, RhiPipelineHandle handle);

#endif
