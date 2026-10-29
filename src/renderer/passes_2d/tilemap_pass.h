#ifndef RENDERER_PASSES_2D_TILEMAP_PASS_H
#define RENDERER_PASSES_2D_TILEMAP_PASS_H

#include "core/compiler_attributes.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_2d/tilemap_component.h"

typedef struct TilemapPassDesc {
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    uint32_t max_visible_chunks;
} TilemapPassDesc;

typedef struct TilemapPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    SpriteVertex2D *vertex_staging;
    uint32_t max_chunks;
    const TilemapComponent *active_map;
    Transform3D active_transform;
    uint32_t visible_chunks;
    uint32_t culled_chunks;
    uint32_t draw_call_count;
    uint32_t total_rebuild_count;
    RenderPassVTable vtable;
} TilemapPass;

ENGINE_NODISCARD EngineResult tilemap_pass_init(
    TilemapPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const TilemapPassDesc *desc);

EngineResult tilemap_pass_cleanup(TilemapPass *pass);

ENGINE_NODISCARD EngineResult tilemap_pass_clear(TilemapPass *pass);

ENGINE_NODISCARD EngineResult tilemap_pass_submit(
    TilemapPass *pass,
    const TilemapComponent *comp,
    const Transform3D *transform);

ENGINE_NODISCARD EngineResult tilemap_pass_get_vtable(
    TilemapPass *pass,
    const RenderPassVTable **out_vtable);

ENGINE_NODISCARD EngineResult tilemap_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult tilemap_pass_execute(
    void *self,
    RenderGraphContext *ctx);

uint32_t tilemap_pass_get_draw_call_count(const TilemapPass *pass);
uint32_t tilemap_pass_get_culled_chunks(const TilemapPass *pass);
uint32_t tilemap_pass_get_visible_chunks(const TilemapPass *pass);
uint32_t tilemap_pass_get_rebuild_count(const TilemapPass *pass);

#endif
