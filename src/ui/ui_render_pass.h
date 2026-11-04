#ifndef UI_UI_RENDER_PASS_H
#define UI_UI_RENDER_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_2d/passes_2d_defs.h"
#include "renderer/rhi/rhi_device.h"
#include "ui/ui_defs.h"
#include "ui/ui_widget_tree.h"

typedef struct UiCanvasPassDesc {
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    RhiTextureHandle default_texture;
    uint32_t max_quads;
} UiCanvasPassDesc;

typedef struct UiCanvasPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiSamplerHandle sampler;
    RhiTextureHandle color_target;
    RhiTextureHandle default_texture;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    SpriteVertex2D *vertex_staging;
    uint32_t max_quads;
    const UiWidgetTree *active_tree;
    float canvas_width;
    float canvas_height;
    RenderPassVTable vtable;
    uint32_t draw_call_count;
    uint32_t quad_count;
    uint32_t uploaded_bytes;
} UiCanvasPass;

ENGINE_NODISCARD EngineResult ui_canvas_pass_init(
    UiCanvasPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const UiCanvasPassDesc *desc);

EngineResult ui_canvas_pass_cleanup(
    UiCanvasPass *pass);

ENGINE_NODISCARD EngineResult ui_canvas_pass_submit(
    UiCanvasPass *pass,
    const UiWidgetTree *tree,
    float canvas_width,
    float canvas_height);

ENGINE_NODISCARD EngineResult ui_canvas_pass_clear(
    UiCanvasPass *pass);

ENGINE_NODISCARD EngineResult ui_canvas_pass_get_vtable(
    UiCanvasPass *pass,
    const RenderPassVTable **out_vtable);

ENGINE_NODISCARD EngineResult ui_canvas_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult ui_canvas_pass_execute(
    void *self,
    RenderGraphContext *ctx);

uint32_t ui_canvas_pass_get_draw_call_count(const UiCanvasPass *pass);
uint32_t ui_canvas_pass_get_quad_count(const UiCanvasPass *pass);
uint32_t ui_canvas_pass_get_uploaded_bytes(const UiCanvasPass *pass);

#endif
