#ifndef RENDERER_PASSES_2D_SPRITE_BATCH_PASS_H
#define RENDERER_PASSES_2D_SPRITE_BATCH_PASS_H

#include "core/compiler_attributes.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_2d/sprite_component.h"

typedef struct SpriteBatchItem {
    Sprite2DComponent sprite;
    Transform3D transform;
} SpriteBatchItem;

typedef struct SpriteBatchPassDesc {
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    uint32_t max_sprites;
} SpriteBatchPassDesc;

typedef struct SpriteBatchPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    SpriteVertex2D *vertex_staging;
    SpriteBatchItem *staged_items;
    uint32_t max_sprites;
    uint32_t staged_count;
    uint32_t culled_count;
    uint32_t drawn_count;
    uint32_t draw_call_count;
    RenderPassVTable vtable;
} SpriteBatchPass;

ENGINE_NODISCARD EngineResult sprite_batch_pass_init(
    SpriteBatchPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const SpriteBatchPassDesc *desc);

EngineResult sprite_batch_pass_cleanup(SpriteBatchPass *pass);

ENGINE_NODISCARD EngineResult sprite_batch_pass_clear(SpriteBatchPass *pass);

ENGINE_NODISCARD EngineResult sprite_batch_pass_submit(
    SpriteBatchPass *pass,
    const Sprite2DComponent *sprite,
    const Transform3D *transform);

ENGINE_NODISCARD EngineResult sprite_batch_pass_get_vtable(
    SpriteBatchPass *pass,
    const RenderPassVTable **out_vtable);

ENGINE_NODISCARD EngineResult sprite_batch_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult sprite_batch_pass_execute(
    void *self,
    RenderGraphContext *ctx);

uint32_t sprite_batch_pass_get_draw_call_count(const SpriteBatchPass *pass);
uint32_t sprite_batch_pass_get_culled_count(const SpriteBatchPass *pass);
uint32_t sprite_batch_pass_get_drawn_count(const SpriteBatchPass *pass);

#endif
