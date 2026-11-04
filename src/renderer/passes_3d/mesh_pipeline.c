#include "renderer/passes_3d/mesh_pipeline.h"
#include "assets/mesh_3d_types.h"
#include "assets/skeletal_types.h"
#include "core/core_defs.h"
#include "renderer/passes_2d/passes_2d_defs.h"
#include "renderer/passes_3d/mesh_pipeline_defs.h"

static EngineResult load_shader(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs, StringView uri,
    RhiShaderStage stage, bool overlay, RhiShaderHandle *out_shader)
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
    desc.sampler_count = stage == RHI_SHADER_STAGE_FRAGMENT ? U32_ONE : U32_ZERO;
    status = rhi_device_create_shader(device, &desc, out_shader);
    engine_result_ignore(allocator_free(allocator, bytes, count));
    return status;
}

EngineResult mesh_pipeline_create(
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
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, overlay, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, overlay, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = overlay ? U32_ZERO : MESH_PIPELINE_MESH_ATTRIBUTES;
        desc.vertex_layout.binding_count = overlay ? U32_ZERO : U32_ONE;
        desc.vertex_layout.attributes[INDEX_FIRST] = (RhiVertexAttribute){U32_ZERO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, position)};
        desc.vertex_layout.attributes[U32_ONE] = (RhiVertexAttribute){U32_ONE, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, normal)};
        desc.vertex_layout.attributes[U32_TWO] = (RhiVertexAttribute){U32_TWO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(Vertex3D, uv0)};
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(Vertex3D), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = !overlay;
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

EngineResult mesh_pipeline_create_effects(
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
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, false, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = MESH_PIPELINE_MESH_ATTRIBUTES;
        desc.vertex_layout.binding_count = U32_ONE;
        desc.vertex_layout.attributes[INDEX_FIRST] = (RhiVertexAttribute){U32_ZERO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, position)};
        desc.vertex_layout.attributes[U32_ONE] = (RhiVertexAttribute){U32_ONE, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, normal)};
        desc.vertex_layout.attributes[U32_TWO] = (RhiVertexAttribute){U32_TWO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(Vertex3D, uv0)};
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(Vertex3D), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = true;
        desc.depth_stencil.depth_write_enable = false;
        desc.depth_stencil.depth_compare_op = RHI_COMPARE_OP_LESS_OR_EQUAL;
        desc.attachment_count = U32_ONE;
        desc.blend_attachments[INDEX_FIRST].color_write_mask = RHI_COLOR_WRITE_MASK_ALL;
        desc.blend_attachments[INDEX_FIRST].blend_enable = true;
        desc.blend_attachments[INDEX_FIRST].src_color_factor = RHI_BLEND_FACTOR_SRC_ALPHA;
        desc.blend_attachments[INDEX_FIRST].dst_color_factor = RHI_BLEND_FACTOR_ONE;
        desc.blend_attachments[INDEX_FIRST].src_alpha_factor = RHI_BLEND_FACTOR_ONE;
        desc.blend_attachments[INDEX_FIRST].dst_alpha_factor = RHI_BLEND_FACTOR_ONE;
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

EngineResult mesh_pipeline_create_alpha_effects(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline)
{
    return mesh_pipeline_create_decals(device, allocator, vfs, vertex_uri, fragment_uri, out_pipeline);
}

EngineResult mesh_pipeline_create_decals(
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
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, false, &desc.shader_fragment);
    }
    if (status == ENGINE_RESULT_OK) {
        desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        desc.vertex_layout.attribute_count = MESH_PIPELINE_MESH_ATTRIBUTES;
        desc.vertex_layout.binding_count = U32_ONE;
        desc.vertex_layout.attributes[INDEX_FIRST] = (RhiVertexAttribute){U32_ZERO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, position)};
        desc.vertex_layout.attributes[U32_ONE] = (RhiVertexAttribute){U32_ONE, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT3, offsetof(Vertex3D, normal)};
        desc.vertex_layout.attributes[U32_TWO] = (RhiVertexAttribute){U32_TWO, U32_ZERO, RHI_VERTEX_FORMAT_FLOAT2, offsetof(Vertex3D, uv0)};
        desc.vertex_layout.bindings[INDEX_FIRST] = (RhiVertexBufferLayout){U32_ZERO, sizeof(Vertex3D), RHI_VERTEX_STEP_PER_VERTEX};
        desc.rasterizer.cull_mode = RHI_CULL_MODE_NONE;
        desc.rasterizer.fill_mode = RHI_FILL_MODE_SOLID;
        desc.depth_stencil.depth_test_enable = true;
        desc.depth_stencil.depth_write_enable = false;
        desc.depth_stencil.depth_compare_op = RHI_COMPARE_OP_LESS_OR_EQUAL;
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
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, false, &desc.shader_fragment);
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
    EngineResult status = load_shader(device, allocator, vfs, vertex_uri, RHI_SHADER_STAGE_VERTEX, false, &desc.shader_vertex);
    if (status == ENGINE_RESULT_OK) {
        status = load_shader(device, allocator, vfs, fragment_uri, RHI_SHADER_STAGE_FRAGMENT, true, &desc.shader_fragment);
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
