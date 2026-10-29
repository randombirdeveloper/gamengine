#ifndef RENDERER_PASSES_3D_SKYBOX_PASS_H
#define RENDERER_PASSES_3D_SKYBOX_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct SkyboxPassDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    RhiTextureHandle cubemap;
} SkyboxPassDesc;

typedef struct SkyboxPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    RhiTextureHandle cubemap;
    RenderPassVTable vtable;
    bool enabled;
    uint32_t draw_call_count;
} SkyboxPass;

ENGINE_NODISCARD EngineResult skybox_pass_init(
    SkyboxPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const SkyboxPassDesc *desc);

EngineResult skybox_pass_cleanup(
    SkyboxPass *pass);

ENGINE_NODISCARD EngineResult skybox_pass_set_cubemap(
    SkyboxPass *pass,
    RhiTextureHandle cubemap);

ENGINE_NODISCARD EngineResult skybox_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult skybox_pass_execute(
    void *self,
    RenderGraphContext *ctx);

const RenderPassVTable *skybox_pass_get_vtable(
    const SkyboxPass *pass);

uint32_t skybox_pass_get_draw_call_count(
    const SkyboxPass *pass);

#endif
