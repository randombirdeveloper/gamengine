#ifndef RENDERER_PASSES_3D_FORWARD_LIT_PASS_H
#define RENDERER_PASSES_3D_FORWARD_LIT_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_3d/mesh_3d_component.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct ForwardLitPassDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    Vec3 ambient_color;
    float ambient_intensity;
} ForwardLitPassDesc;

typedef struct ForwardLitMeshItem {
    StaticMesh3DComponent mesh;
    Transform3D transform;
} ForwardLitMeshItem;

typedef struct ForwardLitPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    Vec3 ambient_color;
    float ambient_intensity;
    ForwardLitMeshItem staged_meshes[PASSES_3D_MAX_VISIBLE_MESHES];
    uint32_t staged_mesh_count;
    RenderPassVTable vtable;
    bool enabled;
    uint32_t draw_call_count;
} ForwardLitPass;

ENGINE_NODISCARD EngineResult forward_lit_pass_init(
    ForwardLitPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const ForwardLitPassDesc *desc);

EngineResult forward_lit_pass_cleanup(
    ForwardLitPass *pass);

ENGINE_NODISCARD EngineResult forward_lit_pass_set_ambient(
    ForwardLitPass *pass,
    Vec3 ambient_color,
    float ambient_intensity);

ENGINE_NODISCARD EngineResult forward_lit_pass_submit_mesh(
    ForwardLitPass *pass,
    const StaticMesh3DComponent *mesh,
    const Transform3D *transform);

ENGINE_NODISCARD EngineResult forward_lit_pass_clear(
    ForwardLitPass *pass);

ENGINE_NODISCARD EngineResult forward_lit_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult forward_lit_pass_execute(
    void *self,
    RenderGraphContext *ctx);

const RenderPassVTable *forward_lit_pass_get_vtable(
    const ForwardLitPass *pass);

uint32_t forward_lit_pass_get_draw_call_count(
    const ForwardLitPass *pass);

#endif
