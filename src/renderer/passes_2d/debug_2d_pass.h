#ifndef RENDERER_PASSES_2D_DEBUG_2D_PASS_H
#define RENDERER_PASSES_2D_DEBUG_2D_PASS_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/ray3.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/passes_2d/debug_2d_pass_defs.h"
#include "renderer/rhi/rhi_device.h"

typedef struct Debug2DPassDesc {
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    uint32_t max_lines;
} Debug2DPassDesc;

typedef struct Debug2DPass {
    Allocator *allocator;
    RhiDevice *device;
    RhiPipelineHandle pipeline;
    RhiTextureHandle color_target;
    RhiBufferHandle vertex_buffer;
    DebugVertex2D *staging_vertices;
    uint32_t max_lines;
    uint32_t line_count;
    bool enabled;
    RenderPassVTable vtable;
    uint32_t draw_call_count;
} Debug2DPass;

ENGINE_NODISCARD EngineResult debug_2d_pass_init(
    Debug2DPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const Debug2DPassDesc *desc);

EngineResult debug_2d_pass_cleanup(
    Debug2DPass *pass);

ENGINE_NODISCARD EngineResult debug_2d_pass_clear(
    Debug2DPass *pass);

void debug_2d_pass_set_enabled(
    Debug2DPass *pass,
    bool enabled);

bool debug_2d_pass_is_enabled(
    const Debug2DPass *pass);

ENGINE_NODISCARD EngineResult debug_2d_pass_add_line(
    Debug2DPass *pass,
    Vec3 start,
    Vec3 end,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_2d_pass_add_box(
    Debug2DPass *pass,
    Vec3 center,
    Vec2 half_extents,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_2d_pass_add_aabb(
    Debug2DPass *pass,
    AABB3 aabb,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_2d_pass_add_circle(
    Debug2DPass *pass,
    Vec3 center,
    float radius,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_2d_pass_add_ray(
    Debug2DPass *pass,
    Ray3 ray,
    float length,
    Vec4 color);

ENGINE_NODISCARD EngineResult debug_2d_pass_get_vtable(
    Debug2DPass *pass,
    const RenderPassVTable **out_vtable);

ENGINE_NODISCARD EngineResult debug_2d_pass_prepare(
    void *self,
    RenderGraphContext *ctx);

ENGINE_NODISCARD EngineResult debug_2d_pass_execute(
    void *self,
    RenderGraphContext *ctx);

uint32_t debug_2d_pass_get_draw_call_count(const Debug2DPass *pass);
uint32_t debug_2d_pass_get_line_count(const Debug2DPass *pass);

#endif
