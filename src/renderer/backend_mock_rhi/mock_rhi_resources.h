#ifndef RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_RESOURCES_H
#define RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_RESOURCES_H

#include "core/compiler_attributes.h"
#include "memory/allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_defs.h"
#include "renderer/rhi/rhi_types.h"

typedef struct MockBufferSlot {
    RhiBufferDesc desc;
    void *data;
    uint32_t generation;
    bool is_active;
} MockBufferSlot;

typedef struct MockTextureSlot {
    RhiTextureDesc desc;
    void *pixels;
    size_t pixel_size;
    uint32_t generation;
    bool is_active;
} MockTextureSlot;

typedef struct MockSamplerSlot {
    RhiSamplerDesc desc;
    uint32_t generation;
    bool is_active;
} MockSamplerSlot;

typedef struct MockShaderSlot {
    RhiShaderDesc desc;
    uint32_t generation;
    bool is_active;
} MockShaderSlot;

typedef struct MockPipelineSlot {
    RhiGraphicsPipelineDesc desc;
    uint32_t generation;
    bool is_active;
} MockPipelineSlot;

typedef struct MockResourcePool {
    Allocator *allocator;
    MockBufferSlot buffers[MOCK_RHI_MAX_BUFFERS];
    MockTextureSlot textures[MOCK_RHI_MAX_TEXTURES];
    MockSamplerSlot samplers[MOCK_RHI_MAX_SAMPLERS];
    MockShaderSlot shaders[MOCK_RHI_MAX_SHADERS];
    MockPipelineSlot pipelines[MOCK_RHI_MAX_PIPELINES];
    uint32_t active_buffer_count;
    uint32_t active_texture_count;
    uint32_t active_sampler_count;
    uint32_t active_shader_count;
    uint32_t active_pipeline_count;
} MockResourcePool;

ENGINE_NODISCARD EngineResult mock_resource_pool_init(MockResourcePool *pool, Allocator *allocator);
EngineResult mock_resource_pool_cleanup(MockResourcePool *pool);

ENGINE_NODISCARD EngineResult mock_resource_pool_create_buffer(MockResourcePool *pool, const RhiBufferDesc *desc, RhiBufferHandle *out_handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_destroy_buffer(MockResourcePool *pool, RhiBufferHandle handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_update_buffer(MockResourcePool *pool, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes);

ENGINE_NODISCARD EngineResult mock_resource_pool_create_texture(MockResourcePool *pool, const RhiTextureDesc *desc, RhiTextureHandle *out_handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_destroy_texture(MockResourcePool *pool, RhiTextureHandle handle);

ENGINE_NODISCARD EngineResult mock_resource_pool_create_sampler(MockResourcePool *pool, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_destroy_sampler(MockResourcePool *pool, RhiSamplerHandle handle);

ENGINE_NODISCARD EngineResult mock_resource_pool_create_shader(MockResourcePool *pool, const RhiShaderDesc *desc, RhiShaderHandle *out_handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_destroy_shader(MockResourcePool *pool, RhiShaderHandle handle);

ENGINE_NODISCARD EngineResult mock_resource_pool_create_pipeline(MockResourcePool *pool, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle);
ENGINE_NODISCARD EngineResult mock_resource_pool_destroy_pipeline(MockResourcePool *pool, RhiPipelineHandle handle);

uint32_t mock_resource_pool_active_count(const MockResourcePool *pool);

#endif
