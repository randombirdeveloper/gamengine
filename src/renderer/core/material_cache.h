#ifndef RENDERER_CORE_MATERIAL_CACHE_H
#define RENDERER_CORE_MATERIAL_CACHE_H

#include "renderer/core/render_defs.h"

typedef struct MaterialStateDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle texture;
    RhiSamplerHandle sampler;
    uint32_t flags;
} MaterialStateDesc;

typedef struct MaterialEntry {
    MaterialStateDesc desc;
    uint32_t id;
    uint64_t hash;
} MaterialEntry;

typedef struct MaterialCache {
    Allocator *allocator;
    MaterialEntry *entries;
    uint32_t count;
    uint32_t capacity;
} MaterialCache;

ENGINE_NODISCARD EngineResult material_cache_init(MaterialCache *cache, Allocator *allocator, uint32_t capacity);

ENGINE_NODISCARD EngineResult material_cache_cleanup(MaterialCache *cache);

ENGINE_NODISCARD EngineResult material_cache_get_or_create(MaterialCache *cache, const MaterialStateDesc *desc, uint32_t *out_material_id);

ENGINE_NODISCARD EngineResult material_cache_get(const MaterialCache *cache, uint32_t material_id, MaterialStateDesc *out_desc);

ENGINE_NODISCARD uint32_t material_cache_count(const MaterialCache *cache);

#endif
