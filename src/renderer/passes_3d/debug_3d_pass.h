#ifndef RENDERER_PASSES_3D_DEBUG_3D_PASS_H
#define RENDERER_PASSES_3D_DEBUG_3D_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/ray3.h"
#include "math/transform3d.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct Debug3DPassDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    uint32_t max_lines;
} Debug3DPassDesc;

typedef struct Debug3DPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiTextureHandle depth_target;
    RhiBufferHandle vertex_buffer;
    DebugVertex3D *staging_vertices;
    uint32_t max_lines;
    uint32_t line_count;
    RenderPassVTable vtable;
    bool enabled;
    uint32_t draw_call_count;
} Debug3DPass;

ENGINE_NODISCARD EngineResult debug_3d_pass_init(
    Debug3DPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const Debug3DPassDesc *desc);

EngineResult debug_3d_pass_cleanup(
    Debug3DPass *pass);

ENGINE_NODISCARD EngineResult debug_3d_pass_clear(
    Debug3DPass *pass);

ENGINE_NODISCARD EngineResult debug_3d_pass_add_line(
    Debug3DPass *pass,
    Vec3 start,
    Vec3 end,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_3d_pass_add_box(
    Debug3DPass *pass,
    AABB3 box,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_3d_pass_add_ray(
    Debug3DPass *pass,
    Ray3 ray,
    float length,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_3d_pass_add_axes(
    Debug3DPass *pass,
    const Transform3D *transform,
    float axis_length);

ENGINE_NODISCARD EngineResult debug_3d_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult debug_3d_pass_execute(
    void *self,
    RenderGraphContext *ctx);

const RenderPassVTable *debug_3d_pass_get_vtable(
    const Debug3DPass *pass);

uint32_t debug_3d_pass_get_line_count(
    const Debug3DPass *pass);

uint32_t debug_3d_pass_get_draw_call_count(
    const Debug3DPass *pass);

#endif
