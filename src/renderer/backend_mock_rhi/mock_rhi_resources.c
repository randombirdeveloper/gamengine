#include "renderer/backend_mock_rhi/mock_rhi_resources.h"
#include <string.h>

EngineResult mock_resource_pool_init(MockResourcePool *pool, Allocator *allocator)
{
    if (pool == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pool, MOCK_RHI_BYTE_ZERO, sizeof(*pool));
    pool->allocator = allocator;
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_cleanup(MockResourcePool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_OK;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_BUFFERS; i += MOCK_RHI_INDEX_STEP) {
        if (pool->buffers[i].data != NULL) {
            engine_result_ignore(allocator_free(pool->allocator, pool->buffers[i].data, pool->buffers[i].desc.size_bytes));
            pool->buffers[i].data = NULL;
        }
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_TEXTURES; i += MOCK_RHI_INDEX_STEP) {
        if (pool->textures[i].pixels != NULL) {
            engine_result_ignore(allocator_free(pool->allocator, pool->textures[i].pixels, pool->textures[i].pixel_size));
            pool->textures[i].pixels = NULL;
        }
    }
    memset(pool, MOCK_RHI_BYTE_ZERO, sizeof(*pool));
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_create_buffer(MockResourcePool *pool, const RhiBufferDesc *desc, RhiBufferHandle *out_handle)
{
    if (pool == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_BUFFERS; i += MOCK_RHI_INDEX_STEP) {
        if (!pool->buffers[i].is_active) {
            void *buf_mem = NULL;
            EngineResult ares = allocator_alloc(pool->allocator, desc->size_bytes, _Alignof(max_align_t), &buf_mem);
            if (ares != ENGINE_RESULT_OK) {
                return ares;
            }
            pool->buffers[i].desc = *desc;
            pool->buffers[i].data = buf_mem;
            pool->buffers[i].generation += MOCK_RHI_COUNT_ONE;
            pool->buffers[i].is_active = true;
            pool->active_buffer_count += MOCK_RHI_COUNT_ONE;
            *out_handle = (RhiBufferHandle){ i, pool->buffers[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult mock_resource_pool_destroy_buffer(MockResourcePool *pool, RhiBufferHandle handle)
{
    if (pool == NULL || handle.slot_index >= MOCK_RHI_MAX_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockBufferSlot *slot = &pool->buffers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (slot->data != NULL) {
        engine_result_ignore(allocator_free(pool->allocator, slot->data, slot->desc.size_bytes));
        slot->data = NULL;
    }
    slot->is_active = false;
    pool->active_buffer_count -= MOCK_RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_update_buffer(MockResourcePool *pool, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    if (pool == NULL || data == NULL || handle.slot_index >= MOCK_RHI_MAX_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockBufferSlot *slot = &pool->buffers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (offset_bytes + size_bytes > slot->desc.size_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memcpy((uint8_t *)slot->data + offset_bytes, data, size_bytes);
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_create_texture(MockResourcePool *pool, const RhiTextureDesc *desc, RhiTextureHandle *out_handle)
{
    if (pool == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_TEXTURES; i += MOCK_RHI_INDEX_STEP) {
        if (!pool->textures[i].is_active) {
            pool->textures[i].desc = *desc;
            pool->textures[i].generation += MOCK_RHI_COUNT_ONE;
            pool->textures[i].is_active = true;
            pool->active_texture_count += MOCK_RHI_COUNT_ONE;
            *out_handle = (RhiTextureHandle){ i, pool->textures[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult mock_resource_pool_destroy_texture(MockResourcePool *pool, RhiTextureHandle handle)
{
    if (pool == NULL || handle.slot_index >= MOCK_RHI_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockTextureSlot *slot = &pool->textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (slot->pixels != NULL) {
        engine_result_ignore(allocator_free(pool->allocator, slot->pixels, slot->pixel_size));
        slot->pixels = NULL;
    }
    slot->is_active = false;
    pool->active_texture_count -= MOCK_RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_create_sampler(MockResourcePool *pool, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle)
{
    if (pool == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_SAMPLERS; i += MOCK_RHI_INDEX_STEP) {
        if (!pool->samplers[i].is_active) {
            pool->samplers[i].desc = *desc;
            pool->samplers[i].generation += MOCK_RHI_COUNT_ONE;
            pool->samplers[i].is_active = true;
            pool->active_sampler_count += MOCK_RHI_COUNT_ONE;
            *out_handle = (RhiSamplerHandle){ i, pool->samplers[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult mock_resource_pool_destroy_sampler(MockResourcePool *pool, RhiSamplerHandle handle)
{
    if (pool == NULL || handle.slot_index >= MOCK_RHI_MAX_SAMPLERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockSamplerSlot *slot = &pool->samplers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    slot->is_active = false;
    pool->active_sampler_count -= MOCK_RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_create_shader(MockResourcePool *pool, const RhiShaderDesc *desc, RhiShaderHandle *out_handle)
{
    if (pool == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_SHADERS; i += MOCK_RHI_INDEX_STEP) {
        if (!pool->shaders[i].is_active) {
            pool->shaders[i].desc = *desc;
            pool->shaders[i].generation += MOCK_RHI_COUNT_ONE;
            pool->shaders[i].is_active = true;
            pool->active_shader_count += MOCK_RHI_COUNT_ONE;
            *out_handle = (RhiShaderHandle){ i, pool->shaders[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult mock_resource_pool_destroy_shader(MockResourcePool *pool, RhiShaderHandle handle)
{
    if (pool == NULL || handle.slot_index >= MOCK_RHI_MAX_SHADERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockShaderSlot *slot = &pool->shaders[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    slot->is_active = false;
    pool->active_shader_count -= MOCK_RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult mock_resource_pool_create_pipeline(MockResourcePool *pool, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle)
{
    if (pool == NULL || desc == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < MOCK_RHI_MAX_PIPELINES; i += MOCK_RHI_INDEX_STEP) {
        if (!pool->pipelines[i].is_active) {
            pool->pipelines[i].desc = *desc;
            pool->pipelines[i].generation += MOCK_RHI_COUNT_ONE;
            pool->pipelines[i].is_active = true;
            pool->active_pipeline_count += MOCK_RHI_COUNT_ONE;
            *out_handle = (RhiPipelineHandle){ i, pool->pipelines[i].generation };
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult mock_resource_pool_destroy_pipeline(MockResourcePool *pool, RhiPipelineHandle handle)
{
    if (pool == NULL || handle.slot_index >= MOCK_RHI_MAX_PIPELINES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockPipelineSlot *slot = &pool->pipelines[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    slot->is_active = false;
    pool->active_pipeline_count -= MOCK_RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

uint32_t mock_resource_pool_active_count(const MockResourcePool *pool)
{
    if (pool == NULL) {
        return MOCK_RHI_COUNT_ZERO;
    }
    return pool->active_buffer_count + pool->active_texture_count +
           pool->active_sampler_count + pool->active_shader_count +
           pool->active_pipeline_count;
}
