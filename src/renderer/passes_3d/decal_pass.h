#ifndef RENDERER_PASSES_3D_DECAL_PASS_H
#define RENDERER_PASSES_3D_DECAL_PASS_H

#include <stddef.h>
#include <stdint.h>
#include "assets/mesh_3d_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "renderer/passes_3d/decal_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct DecalPassInstance {
    Vec3 world_position;
    Vec3 world_normal;
    Vec3 tangent;
    Vec3 bitangent;
    Vec3 local_hit;
    float size;
    float alpha;
    uint32_t color;
    uint32_t material_slot;
    uint32_t receiver_id;
    uint32_t receiver_generation;
    uint32_t session_id;
    Vec3 world_vertices[DECAL_PASS_MAX_POLY_VERTS];
    Vec2 uvs[DECAL_PASS_MAX_POLY_VERTS];
    uint32_t vertex_count;
} DecalPassInstance;

typedef struct DecalPassContext {
    RhiDevice *device;
    RhiCmdList *commands;
    RhiPipelineHandle pipeline;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    RhiTextureHandle albedo;
    RhiTextureHandle material_albedos[DECAL_PASS_MATERIAL_COUNT];
    RhiTextureHandle material_normals[DECAL_PASS_MATERIAL_COUNT];
    RhiSamplerHandle sampler;
    Mat4 view_projection;
    uint32_t index_count;
    float normal_offset;
    Vertex3D *staging_vertices;
    size_t staging_vertex_capacity;
    uint32_t *staging_indices;
    size_t staging_index_capacity;
    RhiTextureHandle default_normal;
    size_t vertex_offset;
    size_t index_offset;
} DecalPassContext;

ENGINE_NODISCARD EngineResult decal_pass_record(
    const DecalPassContext *context,
    const DecalPassInstance *instances,
    size_t instance_count);

#endif
