#include "renderer/passes_3d/mesh_pipeline.h"
#include "assets/mesh_3d_types.h"
#include "assets/skeletal_types.h"
#include "core/core_defs.h"
#include "renderer/passes_2d/passes_2d_defs.h"
#include "renderer/passes_3d/mesh_pipeline_defs.h"

typedef struct Vertex3dPipelineConfig {
    bool overlay;
    bool depth_test;
    bool depth_write;
    bool blend_enable;
    bool additive_blend;
    uint32_t attribute_count;
    uint32_t fragment_sampler_count;
} Vertex3dPipelineConfig;

static EngineResult load_shader(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs, StringView uri,
    RhiShaderStage stage, bool overlay, uint32_t fragment_sampler_count, RhiShaderHandle *out_shader)
{
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(vfs, uri, allocator, &bytes, &count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    RhiShaderDesc desc = {0};
    desc.format = RHI_SHADER_FORMAT_SPIRV;
    desc.stage = stage;
    desc.bytecode = bytes;
    desc.bytecode_size = count;
    desc.entrypoint = MESH_PIPELINE_ENTRYPOINT;
    desc.uniform_buffer_count = stage == RHI_SHADER_STAGE_VERTEX && !overlay ? U32_ONE : U32_ZERO;
    desc.sampler_count = stage == RHI_SHADER_STAGE_FRAGMENT ? fragment_sampler_count : U32_ZERO;
    status = rhi_device_create_shader(device, &desc, out_shader);
    engine_result_ignore(allocator_free(allocator, bytes, count));
    return status;
}

static EngineResult create_vertex3d_pipeline(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri,
    const Vertex3dPipelineConfig *cfg, RhiPipelineHandle *out_pipeline)
{
    if (device == NULL || allocator == NULL || vfs == NULL || cfg == NULL || out_pipeline == NULL ||
        string_view_is_empty(vertex_uri) || string_view_is_empty(fragment_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    RhiGraphicsPipelineDesc desc = {0};
    desc.shader_vertex = RHI_SHADER_HANDLE_INVALID;
    desc.shader_fragment = RHI_SHADER_HANDLE_INVALID;
    EngineResult status = load_shader(
        device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX,
        cfg->overlay, cfg->fragment_sampler_count, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(
            device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT,
            cfg->overlay, cfg->fragment_sampler_count, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = cfg->attribute_count;
        desc.vertex_layout.binding_count = cfg->overlay ? U32_ZERO : U32_ONE;
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_POS] =
            (RhiVertexAttribute){MESH_PIPELINE_ATTR_POS, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, position)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_NORM] =
            (RhiVertexAttribute){MESH_PIPELINE_ATTR_NORM, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, normal)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_UV] =
            (RhiVertexAttribute){MESH_PIPELINE_ATTR_UV, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(Vertex3D, uv0)};
        if (cfg->attribute_count >= MESH_PIPELINE_DECAL_ATTRIBUTES) {
            desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_TANGENT] =
                (RhiVertexAttribute){MESH_PIPELINE_ATTR_TANGENT, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT4, offsetof(Vertex3D, tangent)};
        }
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(Vertex3D), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = cfg->depth_test;
        desc.depth_stencil.depth_write_enable = cfg->depth_write;
        desc.depth_stencil.depth_compare_op = RHI_COMPARE_OP_LESS_OR_EQUAL;
        desc.attachment_count = U32_ONE;
        desc.blend_attachments[INDEX_FIRST].color_write_mask = RHI_COLOR_WRITE_MASK_ALL;
        desc.blend_attachments[INDEX_FIRST].blend_enable = cfg->blend_enable;
        desc.blend_attachments[INDEX_FIRST].src_color_factor = RHI_BLEND_FACTOR_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].dst_color_factor =
            cfg->additive_blend ? RHI_BLEND_FACTOR_ONE : RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].src_alpha_factor = RHI_BLEND_FACTOR_ONE;
        desc.blend_attachments[INDEX_FIRST].dst_alpha_factor =
            cfg->additive_blend ? RHI_BLEND_FACTOR_ONE : RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        status = rhi_device_create_pipeline(device, &desc, out_pipeline);
    }
    if (rhi_shader_handle_is_valid(desc.shader_vertex)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_vertex));
    }
    if (rhi_shader_handle_is_valid(desc.shader_fragment)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_fragment));
    }
    return status;
}

EngineResult mesh_pipeline_create(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, bool overlay, RhiPipelineHandle *out_pipeline)
{
    Vertex3dPipelineConfig cfg = {
        .overlay = overlay,
        .depth_test = !overlay,
        .depth_write = !overlay,
        .blend_enable = overlay,
        .additive_blend = false,
        .attribute_count = overlay ? U32_ZERO : MESH_PIPELINE_MESH_ATTRIBUTES,
        .fragment_sampler_count = U32_ONE
    };
    return create_vertex3d_pipeline(device, allocator, vfs, vertex_uri, fragment_uri, &cfg, out_pipeline);
}

EngineResult mesh_pipeline_create_effects(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline)
{
    Vertex3dPipelineConfig cfg = {
        .overlay = false,
        .depth_test = true,
        .depth_write = false,
        .blend_enable = true,
        .additive_blend = true,
        .attribute_count = MESH_PIPELINE_MESH_ATTRIBUTES,
        .fragment_sampler_count = U32_ONE
    };
    return create_vertex3d_pipeline(device, allocator, vfs, vertex_uri, fragment_uri, &cfg, out_pipeline);
}

EngineResult mesh_pipeline_create_alpha_effects(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline)
{
    Vertex3dPipelineConfig cfg = {
        .overlay = false,
        .depth_test = true,
        .depth_write = false,
        .blend_enable = true,
        .additive_blend = false,
        .attribute_count = MESH_PIPELINE_MESH_ATTRIBUTES,
        .fragment_sampler_count = U32_ONE
    };
    return create_vertex3d_pipeline(device, allocator, vfs, vertex_uri, fragment_uri, &cfg, out_pipeline);
}

EngineResult mesh_pipeline_create_decals(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline)
{
    Vertex3dPipelineConfig cfg = {
        .overlay = false,
        .depth_test = true,
        .depth_write = false,
        .blend_enable = true,
        .additive_blend = false,
        .attribute_count = MESH_PIPELINE_DECAL_ATTRIBUTES,
        .fragment_sampler_count = MESH_PIPELINE_DECAL_SAMPLERS
    };
    return create_vertex3d_pipeline(device, allocator, vfs, vertex_uri, fragment_uri, &cfg, out_pipeline);
}

EngineResult mesh_pipeline_create_skinned(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, bool overlay, RhiPipelineHandle *out_pipeline)
{
    if (device == NULL || allocator == NULL || vfs == NULL || out_pipeline == NULL ||
        string_view_is_empty(vertex_uri) || string_view_is_empty(fragment_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    RhiGraphicsPipelineDesc desc = {0};
    desc.shader_vertex = RHI_SHADER_HANDLE_INVALID;
    desc.shader_fragment = RHI_SHADER_HANDLE_INVALID;
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, U32_ONE, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, false, U32_ONE, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = MESH_PIPELINE_SKINNED_ATTRIBUTES;
        desc.vertex_layout.binding_count = U32_ONE;
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_POS] = (RhiVertexAttribute){MESH_PIPELINE_ATTR_POS, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(SkinnedVertex, position)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_NORM] = (RhiVertexAttribute){MESH_PIPELINE_ATTR_NORM, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(SkinnedVertex, normal)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_UV] = (RhiVertexAttribute){MESH_PIPELINE_ATTR_UV, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(SkinnedVertex, uv)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_JOINTS] = (RhiVertexAttribute){MESH_PIPELINE_ATTR_JOINTS, U32_ZERO, RHI_VERTEX_FORMAT_UBYTE4, offsetof(SkinnedVertex, joint_indices)};
        desc.vertex_layout.attributes[MESH_PIPELINE_ATTR_WEIGHTS] = (RhiVertexAttribute){MESH_PIPELINE_ATTR_WEIGHTS, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT4, offsetof(SkinnedVertex, joint_weights)};
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(SkinnedVertex), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = true;
        desc.depth_stencil.depth_write_enable = !overlay;
        desc.depth_stencil.depth_compare_op = RHI_COMPARE_OP_LESS_OR_EQUAL;
        desc.attachment_count = U32_ONE;
        desc.blend_attachments[INDEX_FIRST].color_write_mask = RHI_COLOR_WRITE_MASK_ALL;
        desc.blend_attachments[INDEX_FIRST].blend_enable = overlay;
        desc.blend_attachments[INDEX_FIRST].src_color_factor = RHI_BLEND_FACTOR_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].dst_color_factor = RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].src_alpha_factor = RHI_BLEND_FACTOR_ONE;
        desc.blend_attachments[INDEX_FIRST].dst_alpha_factor = RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        status = rhi_device_create_pipeline(device, &desc, out_pipeline);
    }
    if (rhi_shader_handle_is_valid(desc.shader_vertex)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_vertex));
    }
    if (rhi_shader_handle_is_valid(desc.shader_fragment)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_fragment));
    }
    return status;
}

EngineResult mesh_pipeline_create_ui(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline)
{
    if (device == NULL || allocator == NULL || vfs == NULL || out_pipeline == NULL ||
        string_view_is_empty(vertex_uri) || string_view_is_empty(fragment_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    RhiGraphicsPipelineDesc desc = {0};
    desc.shader_vertex = RHI_SHADER_HANDLE_INVALID;
    desc.shader_fragment = RHI_SHADER_HANDLE_INVALID;
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, U32_ONE, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, true, U32_ONE, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = MESH_PIPELINE_MESH_ATTRIBUTES;
        desc.vertex_layout.binding_count = U32_ONE;
        desc.vertex_layout.attributes[INDEX_FIRST] = (RhiVertexAttribute){U32_ZERO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(SpriteVertex2D, position)};
        desc.vertex_layout.attributes[U32_ONE] = (RhiVertexAttribute){U32_ONE, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(SpriteVertex2D, uv)};
        desc.vertex_layout.attributes[U32_TWO] = (RhiVertexAttribute){U32_TWO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT4, offsetof(SpriteVertex2D, color)};
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(SpriteVertex2D), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = false;
        desc.depth_stencil.depth_write_enable = false;
        desc.depth_stencil.depth_compare_op = RHI_COMPARE_OP_ALWAYS;
        desc.attachment_count = U32_ONE;
        desc.blend_attachments[INDEX_FIRST].color_write_mask = RHI_COLOR_WRITE_MASK_ALL;
        desc.blend_attachments[INDEX_FIRST].blend_enable = true;
        desc.blend_attachments[INDEX_FIRST].src_color_factor = RHI_BLEND_FACTOR_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].dst_color_factor = RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].src_alpha_factor = RHI_BLEND_FACTOR_ONE;
        desc.blend_attachments[INDEX_FIRST].dst_alpha_factor = RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        status = rhi_device_create_pipeline(device, &desc, out_pipeline);
    }
    if (rhi_shader_handle_is_valid(desc.shader_vertex)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_vertex));
    }
    if (rhi_shader_handle_is_valid(desc.shader_fragment)) {
        engine_result_ignore(rhi_device_destroy_shader(device, desc.shader_fragment));
    }
    return status;
}
