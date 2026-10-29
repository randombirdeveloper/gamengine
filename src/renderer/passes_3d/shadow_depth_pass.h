#ifndef RENDERER_PASSES_3D_SHADOW_DEPTH_PASS_H
#define RENDERER_PASSES_3D_SHADOW_DEPTH_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_3d/mesh_3d_component.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct ShadowDepthPassDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle depth_target;
    uint32_t resolution;
} ShadowDepthPassDesc;

typedef struct ShadowDepthPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiTextureHandle depth_target;
    uint32_t resolution;
    Mat4 light_view_proj;
    Frustum light_frustum;
    RenderPassVTable vtable;
    bool enabled;
    uint32_t draw_call_count;
} ShadowDepthPass;

ENGINE_NODISCARD EngineResult shadow_depth_pass_init(
    ShadowDepthPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const ShadowDepthPassDesc *desc);

EngineResult shadow_depth_pass_cleanup(
    ShadowDepthPass *pass);

ENGINE_NODISCARD EngineResult shadow_depth_pass_set_light(
    ShadowDepthPass *pass,
    Vec3 light_dir,
    const AABB3 *scene_bounds);

ENGINE_NODISCARD EngineResult shadow_depth_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult shadow_depth_pass_execute(
    void *self,
    RenderGraphContext *ctx);

const RenderPassVTable *shadow_depth_pass_get_vtable(
    const ShadowDepthPass *pass);

uint32_t shadow_depth_pass_get_draw_call_count(
    const ShadowDepthPass *pass);

#endif
