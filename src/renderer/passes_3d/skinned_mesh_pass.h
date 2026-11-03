#ifndef RENDERER_SKINNED_MESH_PASS_H
#define RENDERER_SKINNED_MESH_PASS_H

#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"
#include "math/vec3.h"
#include "renderer/passes_3d/skinned_mesh_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct SkinnedMeshPassContext {
    RhiCmdList *commands;
    RhiPipelineHandle pipeline;
    RhiTextureHandle albedo;
    RhiSamplerHandle sampler;
    Mat4 view_projection;
} SkinnedMeshPassContext;

typedef struct SkinnedMeshDrawItem {
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    uint32_t index_count;
    Mat4 model;
    Vec4 tint;
    const Mat4 *palette;
    uint32_t joint_count;
} SkinnedMeshDrawItem;

ENGINE_NODISCARD EngineResult skinned_mesh_pass_draw(
    const SkinnedMeshPassContext *context,
    const SkinnedMeshDrawItem *item);

ENGINE_NODISCARD EngineResult skinned_mesh_cpu_skin_vertex(
    const SkinnedVertex *vertex,
    const Mat4 *palette,
    uint32_t joint_count,
    Mat4 model,
    Vec3 *out_world_pos,
    Vec3 *out_world_norm);

#endif
