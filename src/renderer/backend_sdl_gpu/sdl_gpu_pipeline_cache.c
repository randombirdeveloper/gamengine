#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline.h"

EngineResult sdl_gpu_pipeline_cache_init(SdlGpuPipelineCache *cache, Allocator *allocator, SDL_GPUDevice *device)
{
    if (cache == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(cache, SDL_GPU_BYTE_ZERO, sizeof(*cache));
    cache->allocator = allocator;
    cache->device = device;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_pipeline_cache_cleanup(SdlGpuPipelineCache *cache)
{
    if (cache == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (cache->device != NULL) {
        for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_SHADERS; i += SDL_GPU_INDEX_STEP) {
            if (cache->shaders[i].is_active && cache->shaders[i].shader != NULL) {
                SDL_ReleaseGPUShader(cache->device, cache->shaders[i].shader);
            }
        }
        for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_PIPELINES; i += SDL_GPU_INDEX_STEP) {
            if (cache->pipelines[i].is_active && cache->pipelines[i].pipeline != NULL) {
                sdl_gpu_pipeline_destroy(cache->device, cache->pipelines[i].pipeline);
            }
        }
    }
    memset(cache, SDL_GPU_BYTE_ZERO, sizeof(*cache));
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_pipeline_cache_create_shader(SdlGpuPipelineCache *cache, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    if (cache == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult val = rhi_shader_desc_validate(desc);
    if (val != ENGINE_RESULT_OK) {
        return val;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_SHADERS; i += SDL_GPU_INDEX_STEP) {
        if (!cache->shaders[i].is_active) {
            SDL_GPUShader *sh = NULL;
            if (cache->device != NULL) {
                SDL_GPUShaderCreateInfo ci;
                memset(&ci, SDL_GPU_BYTE_ZERO, sizeof(ci));
                ci.code = desc->bytecode;
                ci.code_size = desc->bytecode_size;
                ci.entrypoint = desc->entrypoint;
                ci.num_uniform_buffers = desc->uniform_buffer_count;
                ci.num_samplers = desc->sampler_count;
                ci.format = (desc->format == RHI_SHADER_FORMAT_SPIRV) ? SDL_GPU_SHADERFORMAT_SPIRV :
                            (desc->format == RHI_SHADER_FORMAT_DXIL) ? SDL_GPU_SHADERFORMAT_DXIL : SDL_GPU_SHADERFORMAT_MSL;
                ci.stage = (desc->stage == RHI_SHADER_STAGE_VERTEX) ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
                sh = SDL_CreateGPUShader(cache->device, &ci);
                if (sh == NULL) {
                    return ENGINE_RESULT_ERR_RHI_SHADER_INVALID;
                }
            }
            cache->shaders[i].shader = sh;
            cache->shaders[i].desc = *desc;
            cache->shaders[i].desc.bytecode = NULL;
            cache->shaders[i].generation += SDL_GPU_COUNT_ONE;
            cache->shaders[i].is_active = true;
            cache->active_shader_count += SDL_GPU_COUNT_ONE;
            *out_handle = (RhiShaderHandle){ i, cache->shaders[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult sdl_gpu_pipeline_cache_destroy_shader(SdlGpuPipelineCache *cache, RhiShaderHandle handle)
{
    if (cache == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_SHADERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuShaderSlot *slot = &cache->shaders[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (cache->device != NULL && slot->shader != NULL) {
        SDL_ReleaseGPUShader(cache->device, slot->shader);
    }
    slot->shader = NULL;
    slot->is_active = false;
    cache->active_shader_count -= SDL_GPU_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_pipeline_cache_create_pipeline(
    SdlGpuPipelineCache *cache,
    const RhiGraphicsPipelineDesc *desc,
    SDL_GPUTextureFormat default_color_format,
    RhiPipelineHandle *out_handle)
{
    if (cache == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < SDL_GPU_BACKEND_MAX_PIPELINES; i += SDL_GPU_INDEX_STEP) {
        if (!cache->pipelines[i].is_active) {
            SDL_GPUShader *vsh = (desc->shader_vertex.slot_index < SDL_GPU_BACKEND_MAX_SHADERS) ?
                cache->shaders[desc->shader_vertex.slot_index].shader : NULL;
            SDL_GPUShader *fsh = (desc->shader_fragment.slot_index < SDL_GPU_BACKEND_MAX_SHADERS) ?
                cache->shaders[desc->shader_fragment.slot_index].shader : NULL;
            SDL_GPUGraphicsPipeline *pipe = NULL;
            EngineResult pipe_res = sdl_gpu_pipeline_create(cache->device, desc, vsh, fsh, default_color_format, &pipe);
            if (pipe_res != ENGINE_RESULT_OK) {
                return pipe_res;
            }
            cache->pipelines[i].pipeline = pipe;
            cache->pipelines[i].desc = *desc;
            cache->pipelines[i].generation += SDL_GPU_COUNT_ONE;
            cache->pipelines[i].is_active = true;
            cache->active_pipeline_count += SDL_GPU_COUNT_ONE;
            *out_handle = (RhiPipelineHandle){ i, cache->pipelines[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult sdl_gpu_pipeline_cache_destroy_pipeline(SdlGpuPipelineCache *cache, RhiPipelineHandle handle)
{
    if (cache == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_PIPELINES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuPipelineSlot *slot = &cache->pipelines[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (cache->device != NULL && slot->pipeline != NULL) {
        sdl_gpu_pipeline_destroy(cache->device, slot->pipeline);
    }
    slot->pipeline = NULL;
    slot->is_active = false;
    cache->active_pipeline_count -= SDL_GPU_COUNT_ONE;
    return ENGINE_RESULT_OK;
}
