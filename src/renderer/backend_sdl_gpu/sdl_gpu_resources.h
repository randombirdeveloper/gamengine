#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_RESOURCES_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_RESOURCES_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "memory/allocator.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/rhi/rhi_types.h"

typedef struct SdlGpuBufferSlot {
    SDL_GPUBuffer *buffer;
    RhiBufferDesc desc;
    uint32_t generation;
    bool is_active;
} SdlGpuBufferSlot;

typedef struct SdlGpuTextureSlot {
    SDL_GPUTexture *texture;
    RhiTextureDesc desc;
    uint32_t generation;
    bool is_active;
} SdlGpuTextureSlot;

typedef struct SdlGpuSamplerSlot {
    SDL_GPUSampler *sampler;
    RhiSamplerDesc desc;
    uint32_t generation;
    bool is_active;
} SdlGpuSamplerSlot;

struct SdlGpuRetirementQueue;

typedef struct SdlGpuResources {
    Allocator *allocator;
    SDL_GPUDevice *device;
    struct SdlGpuRetirementQueue *retirement;
    SdlGpuBufferSlot buffers[SDL_GPU_BACKEND_MAX_BUFFERS];
    SdlGpuTextureSlot textures[SDL_GPU_BACKEND_MAX_TEXTURES];
    SdlGpuSamplerSlot samplers[SDL_GPU_BACKEND_MAX_SAMPLERS];
    uint32_t active_buffer_count;
    uint32_t active_texture_count;
    uint32_t active_sampler_count;
} SdlGpuResources;

ENGINE_NODISCARD EngineResult sdl_gpu_resources_init(SdlGpuResources *res, Allocator *allocator, SDL_GPUDevice *device);
void sdl_gpu_resources_set_retirement(SdlGpuResources *res, struct SdlGpuRetirementQueue *retirement);
EngineResult sdl_gpu_resources_cleanup(SdlGpuResources *res);

ENGINE_NODISCARD EngineResult sdl_gpu_resources_create_buffer(SdlGpuResources *res, const RhiBufferDesc *desc, RhiBufferHandle *out_handle);
ENGINE_NODISCARD EngineResult sdl_gpu_resources_destroy_buffer(SdlGpuResources *res, RhiBufferHandle handle);

ENGINE_NODISCARD EngineResult sdl_gpu_resources_create_texture(SdlGpuResources *res, const RhiTextureDesc *desc, RhiTextureHandle *out_handle);
ENGINE_NODISCARD EngineResult sdl_gpu_resources_destroy_texture(SdlGpuResources *res, RhiTextureHandle handle);

ENGINE_NODISCARD EngineResult sdl_gpu_resources_create_sampler(SdlGpuResources *res, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle);
ENGINE_NODISCARD EngineResult sdl_gpu_resources_destroy_sampler(SdlGpuResources *res, RhiSamplerHandle handle);

#endif
