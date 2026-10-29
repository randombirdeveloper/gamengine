#include "renderer/rhi/rhi_types.h"

EngineResult rhi_buffer_desc_validate(const RhiBufferDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->size_bytes == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->usage_flags == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult rhi_texture_desc_validate(const RhiTextureDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->width == RHI_COUNT_ZERO || desc->height == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->layer_count == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->mip_levels == RHI_COUNT_ZERO || desc->mip_levels > RHI_MAX_MIP_LEVELS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->sample_count == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->format == RHI_TEXTURE_FORMAT_UNKNOWN || desc->format >= RHI_TEXTURE_FORMAT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->usage_flags == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult rhi_sampler_desc_validate(const RhiSamplerDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->max_anisotropy < RHI_FLOAT_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult rhi_shader_desc_validate(const RhiShaderDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->bytecode == NULL || desc->bytecode_size == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->entrypoint == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult rhi_vertex_layout_desc_validate(const RhiVertexLayoutDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->attribute_count > RHI_MAX_VERTEX_ATTRIBUTES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->binding_count > RHI_MAX_VERTEX_BUFFER_SLOTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = RHI_INDEX_ZERO; i < desc->attribute_count; i += RHI_INDEX_STEP) {
        if (desc->binding_count > RHI_INDEX_ZERO && desc->attributes[i].buffer_slot >= desc->binding_count) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult rhi_pipeline_desc_validate(const RhiGraphicsPipelineDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!rhi_shader_handle_is_valid(desc->shader_vertex)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!rhi_shader_handle_is_valid(desc->shader_fragment)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->attachment_count > RHI_MAX_COLOR_ATTACHMENTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return rhi_vertex_layout_desc_validate(&desc->vertex_layout);
}

EngineResult rhi_render_pass_desc_validate(const RhiRenderPassDesc *desc)
{
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->color_attachment_count > RHI_MAX_COLOR_ATTACHMENTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->color_attachment_count == RHI_COUNT_ZERO && !desc->has_depth_stencil) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = RHI_INDEX_ZERO; i < desc->color_attachment_count; i += RHI_INDEX_STEP) {
        if (!rhi_texture_handle_is_valid(desc->color_attachments[i].texture)) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    if (desc->has_depth_stencil && !rhi_texture_handle_is_valid(desc->depth_stencil_attachment.texture)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}
