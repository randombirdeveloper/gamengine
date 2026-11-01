#include "renderer/backend_sdl_gpu/sdl_gpu_resources.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_state_mapping.h"

EngineResult sdl_gpu_resources_init(SdlGpuResources *res, Allocator *allocator, SDL_GPUDevice *device)
{
    if (res == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(res, SDL_GPU_BYTE_ZERO, sizeof(*res));
    res->allocator = allocator;
    res->device = device;
    return ENGINE_RESULT_OK;
}

void sdl_gpu_resources_set_retirement(SdlGpuResources *res, struct SdlGpuRetirementQueue *retirement)
{
    if (res != NULL) {
        res->retirement = retirement;
    }
}

EngineResult sdl_gpu_resources_cleanup(SdlGpuResources *res)
{
    if (res == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (res->device != NULL) {
        for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_BUFFERS; i += SDL_GPU_INDEX_STEP) {
            if (res->buffers[i].is_active && res->buffers[i].buffer != NULL) {
                SDL_ReleaseGPUBuffer(res->device, res->buffers[i].buffer);
            }
        }
        for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_TEXTURES; i += SDL_GPU_INDEX_STEP) {
            if (res->textures[i].is_active && res->textures[i].texture != NULL) {
                SDL_ReleaseGPUTexture(res->device, res->textures[i].texture);
            }
        }
        for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_SAMPLERS; i += SDL_GPU_INDEX_STEP) {
            if (res->samplers[i].is_active && res->samplers[i].sampler != NULL) {
                SDL_ReleaseGPUSampler(res->device, res->samplers[i].sampler);
            }
        }
    }
    memset(res, SDL_GPU_BYTE_ZERO, sizeof(*res));
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_resources_create_buffer(SdlGpuResources *res, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    if (res == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult val = rhi_buffer_desc_validate(desc);
    if (val != ENGINE_RESULT_OK) {
        return val;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_BUFFERS; i += SDL_GPU_INDEX_STEP) {
        if (!res->buffers[i].is_active) {
            SDL_GPUBuffer *buf = NULL;
            if (res->device != NULL) {
                SDL_GPUBufferCreateInfo ci;
                memset(&ci, SDL_GPU_BYTE_ZERO, sizeof(ci));
                ci.size = (Uint32)desc->size_bytes;
                if (desc->usage_flags & RHI_BUFFER_USAGE_VERTEX) {
                    ci.usage |= SDL_GPU_BUFFERUSAGE_VERTEX;
                }
                if (desc->usage_flags & RHI_BUFFER_USAGE_INDEX) {
                    ci.usage |= SDL_GPU_BUFFERUSAGE_INDEX;
                }
                if (desc->usage_flags & RHI_BUFFER_USAGE_UNIFORM) {
                    ci.usage |= SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
                }
                buf = SDL_CreateGPUBuffer(res->device, &ci);
                if (buf == NULL) {
                    return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                }
            }
            res->buffers[i].buffer = buf;
            res->buffers[i].desc = *desc;
            res->buffers[i].generation += SDL_GPU_COUNT_ONE;
            res->buffers[i].is_active = true;
            res->active_buffer_count += SDL_GPU_COUNT_ONE;
            *out_handle = (RhiBufferHandle){ i, res->buffers[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult sdl_gpu_resources_destroy_buffer(SdlGpuResources *res, RhiBufferHandle handle)
{
    if (res == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuBufferSlot *slot = &res->buffers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (res->device != NULL && slot->buffer != NULL) {
        if (res->retirement != NULL) {
            engine_result_ignore(sdl_gpu_retirement_push(res->retirement, SDL_GPU_RETIRE_BUFFER, slot->buffer, NULL));
        } else {
            SDL_ReleaseGPUBuffer(res->device, slot->buffer);
        }
    }
    slot->buffer = NULL;
    slot->is_active = false;
    res->active_buffer_count -= SDL_GPU_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_resources_create_texture(SdlGpuResources *res, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    if (res == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult val = rhi_texture_desc_validate(desc);
    if (val != ENGINE_RESULT_OK) {
        return val;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_TEXTURES; i += SDL_GPU_INDEX_STEP) {
        if (!res->textures[i].is_active) {
            SDL_GPUTexture *tex = NULL;
            if (res->device != NULL) {
                SDL_GPUTextureCreateInfo ci;
                memset(&ci, SDL_GPU_BYTE_ZERO, sizeof(ci));
                ci.type = (desc->dimension == RHI_TEXTURE_DIMENSION_2D_ARRAY) ? SDL_GPU_TEXTURETYPE_2D_ARRAY :
                          (desc->dimension == RHI_TEXTURE_DIMENSION_3D) ? SDL_GPU_TEXTURETYPE_3D :
                          (desc->dimension == RHI_TEXTURE_DIMENSION_CUBE) ? SDL_GPU_TEXTURETYPE_CUBE : SDL_GPU_TEXTURETYPE_2D;
                EngineResult tf_res = sdl_gpu_map_texture_format(desc->format, &ci.format);
                if (tf_res != ENGINE_RESULT_OK) {
                    return tf_res;
                }
                ci.width = desc->width;
                ci.height = desc->height;
                ci.layer_count_or_depth = desc->layer_count;
                ci.num_levels = desc->mip_levels;
                ci.sample_count = SDL_GPU_SAMPLECOUNT_1;
                if (desc->usage_flags & RHI_TEXTURE_USAGE_SAMPLING) {
                    ci.usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
                }
                if (desc->usage_flags & RHI_TEXTURE_USAGE_COLOR_TARGET) {
                    ci.usage |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
                }
                if (desc->usage_flags & RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET) {
                    ci.usage |= SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
                }
                tex = SDL_CreateGPUTexture(res->device, &ci);
                if (tex == NULL) {
                    return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                }
            }
            res->textures[i].texture = tex;
            res->textures[i].desc = *desc;
            res->textures[i].generation += SDL_GPU_COUNT_ONE;
            res->textures[i].is_active = true;
            res->active_texture_count += SDL_GPU_COUNT_ONE;
            *out_handle = (RhiTextureHandle){ i, res->textures[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult sdl_gpu_resources_destroy_texture(SdlGpuResources *res, RhiTextureHandle handle)
{
    if (res == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuTextureSlot *slot = &res->textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (res->device != NULL && slot->texture != NULL) {
        if (res->retirement != NULL) {
            engine_result_ignore(sdl_gpu_retirement_push(res->retirement, SDL_GPU_RETIRE_TEXTURE, slot->texture, NULL));
        } else {
            SDL_ReleaseGPUTexture(res->device, slot->texture);
        }
    }
    slot->texture = NULL;
    slot->is_active = false;
    res->active_texture_count -= SDL_GPU_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_resources_create_sampler(SdlGpuResources *res, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    if (res == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_SAMPLERS; i += SDL_GPU_INDEX_STEP) {
        if (!res->samplers[i].is_active) {
            SDL_GPUSampler *smp = NULL;
            if (res->device != NULL) {
                SDL_GPUSamplerCreateInfo ci;
                memset(&ci, SDL_GPU_BYTE_ZERO, sizeof(ci));
                engine_result_ignore(sdl_gpu_map_filter(desc->min_filter, &ci.min_filter));
                engine_result_ignore(sdl_gpu_map_filter(desc->mag_filter, &ci.mag_filter));
                engine_result_ignore(sdl_gpu_map_address_mode(desc->address_u, &ci.address_mode_u));
                engine_result_ignore(sdl_gpu_map_address_mode(desc->address_v, &ci.address_mode_v));
                engine_result_ignore(sdl_gpu_map_address_mode(desc->address_w, &ci.address_mode_w));
                ci.max_anisotropy = desc->max_anisotropy;
                ci.enable_anisotropy = (desc->max_anisotropy > RHI_FLOAT_ONE);
                smp = SDL_CreateGPUSampler(res->device, &ci);
                if (smp == NULL) {
                    return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
                }
            }
            res->samplers[i].sampler = smp;
            res->samplers[i].desc = *desc;
            res->samplers[i].generation += SDL_GPU_COUNT_ONE;
            res->samplers[i].is_active = true;
            res->active_sampler_count += SDL_GPU_COUNT_ONE;
            *out_handle = (RhiSamplerHandle){ i, res->samplers[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult sdl_gpu_resources_destroy_sampler(SdlGpuResources *res, RhiSamplerHandle handle)
{
    if (res == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_SAMPLERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuSamplerSlot *slot = &res->samplers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (res->device != NULL && slot->sampler != NULL) {
        if (res->retirement != NULL) {
            engine_result_ignore(sdl_gpu_retirement_push(res->retirement, SDL_GPU_RETIRE_SAMPLER, slot->sampler, NULL));
        } else {
            SDL_ReleaseGPUSampler(res->device, slot->sampler);
        }
    }
    slot->sampler = NULL;
    slot->is_active = false;
    res->active_sampler_count -= SDL_GPU_COUNT_ONE;
    return ENGINE_RESULT_OK;
}
