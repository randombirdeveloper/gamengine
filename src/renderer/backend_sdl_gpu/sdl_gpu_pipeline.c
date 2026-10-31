#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_state_mapping.h"

EngineResult sdl_gpu_pipeline_create(
    SDL_GPUDevice *device,
    const RhiGraphicsPipelineDesc *desc,
    SDL_GPUShader *vertex_shader,
    SDL_GPUShader *fragment_shader,
    SDL_GPUTextureFormat default_color_format,
    SDL_GPUGraphicsPipeline **out_pipeline)
{
    if (desc == NULL || out_pipeline == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult val = rhi_pipeline_desc_validate(desc);
    if (val != ENGINE_RESULT_OK) {
        return val;
    }
    SDL_GPUVertexBufferDescription vertex_buffer_descs[RHI_MAX_VERTEX_BUFFER_SLOTS];
    memset(vertex_buffer_descs, SDL_GPU_BYTE_ZERO, sizeof(vertex_buffer_descs));
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < desc->vertex_layout.binding_count; i += SDL_GPU_INDEX_STEP) {
        vertex_buffer_descs[i].slot = desc->vertex_layout.bindings[i].slot;
        vertex_buffer_descs[i].pitch = desc->vertex_layout.bindings[i].stride_bytes;
        vertex_buffer_descs[i].input_rate = (desc->vertex_layout.bindings[i].step_rate == RHI_VERTEX_STEP_PER_INSTANCE) ?
            SDL_GPU_VERTEXINPUTRATE_INSTANCE : SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertex_buffer_descs[i].instance_step_rate = SDL_GPU_COUNT_ZERO;
    }
    SDL_GPUVertexAttribute vertex_attribs[RHI_MAX_VERTEX_ATTRIBUTES];
    memset(vertex_attribs, SDL_GPU_BYTE_ZERO, sizeof(vertex_attribs));
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < desc->vertex_layout.attribute_count; i += SDL_GPU_INDEX_STEP) {
        vertex_attribs[i].location = desc->vertex_layout.attributes[i].location;
        vertex_attribs[i].buffer_slot = desc->vertex_layout.attributes[i].buffer_slot;
        vertex_attribs[i].offset = desc->vertex_layout.attributes[i].offset_bytes;
        EngineResult vf_res = sdl_gpu_map_vertex_format(desc->vertex_layout.attributes[i].format, &vertex_attribs[i].format);
        if (vf_res != ENGINE_RESULT_OK) {
            return vf_res;
        }
    }
    SDL_GPUGraphicsPipelineCreateInfo ci;
    memset(&ci, SDL_GPU_BYTE_ZERO, sizeof(ci));
    ci.vertex_shader = vertex_shader;
    ci.fragment_shader = fragment_shader;
    ci.vertex_input_state.vertex_buffer_descriptions = vertex_buffer_descs;
    ci.vertex_input_state.num_vertex_buffers = desc->vertex_layout.binding_count;
    ci.vertex_input_state.vertex_attributes = vertex_attribs;
    ci.vertex_input_state.num_vertex_attributes = desc->vertex_layout.attribute_count;
    EngineResult pt_res = sdl_gpu_map_primitive_topology(desc->topology, &ci.primitive_type);
    if (pt_res != ENGINE_RESULT_OK) {
        return pt_res;
    }
    EngineResult cm_res = sdl_gpu_map_cull_mode(desc->rasterizer.cull_mode, &ci.rasterizer_state.cull_mode);
    if (cm_res != ENGINE_RESULT_OK) {
        return cm_res;
    }
    EngineResult fm_res = sdl_gpu_map_fill_mode(desc->rasterizer.fill_mode, &ci.rasterizer_state.fill_mode);
    if (fm_res != ENGINE_RESULT_OK) {
        return fm_res;
    }
    ci.depth_stencil_state.enable_depth_test = desc->depth_stencil.depth_test_enable;
    ci.depth_stencil_state.enable_depth_write = desc->depth_stencil.depth_write_enable;
    EngineResult co_res = sdl_gpu_map_compare_op(desc->depth_stencil.depth_compare_op, &ci.depth_stencil_state.compare_op);
    if (co_res != ENGINE_RESULT_OK) {
        return co_res;
    }
    SDL_GPUColorTargetDescription color_descs[RHI_MAX_COLOR_ATTACHMENTS];
    memset(color_descs, SDL_GPU_BYTE_ZERO, sizeof(color_descs));
    uint32_t color_count = desc->attachment_count;
    if (color_count == SDL_GPU_COUNT_ZERO && !desc->depth_stencil.depth_test_enable) {
        color_descs[SDL_GPU_INDEX_ZERO].format = default_color_format;
        color_count = SDL_GPU_COUNT_ONE;
    }
    for (uint32_t i = SDL_GPU_INDEX_ZERO; i < color_count; i += SDL_GPU_INDEX_STEP) {
        color_descs[i].format = default_color_format;
        if (i < desc->attachment_count) {
            color_descs[i].blend_state.enable_blend = desc->blend_attachments[i].blend_enable;
            engine_result_ignore(sdl_gpu_map_blend_factor(desc->blend_attachments[i].src_color_factor, &color_descs[i].blend_state.src_color_blendfactor));
            engine_result_ignore(sdl_gpu_map_blend_factor(desc->blend_attachments[i].dst_color_factor, &color_descs[i].blend_state.dst_color_blendfactor));
            engine_result_ignore(sdl_gpu_map_blend_op(desc->blend_attachments[i].color_op, &color_descs[i].blend_state.color_blend_op));
            engine_result_ignore(sdl_gpu_map_blend_factor(desc->blend_attachments[i].src_alpha_factor, &color_descs[i].blend_state.src_alpha_blendfactor));
            engine_result_ignore(sdl_gpu_map_blend_factor(desc->blend_attachments[i].dst_alpha_factor, &color_descs[i].blend_state.dst_alpha_blendfactor));
            engine_result_ignore(sdl_gpu_map_blend_op(desc->blend_attachments[i].alpha_op, &color_descs[i].blend_state.alpha_blend_op));
            color_descs[i].blend_state.color_write_mask = (Uint8)desc->blend_attachments[i].color_write_mask;
        }
    }
    ci.target_info.color_target_descriptions = color_descs;
    ci.target_info.num_color_targets = color_count;
    ci.target_info.has_depth_stencil_target = desc->depth_stencil.depth_test_enable;
    if (desc->depth_stencil.depth_test_enable) {
        ci.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    }
    if (device == NULL) {
        *out_pipeline = (SDL_GPUGraphicsPipeline *)vertex_shader;
        return ENGINE_RESULT_OK;
    }
    SDL_GPUGraphicsPipeline *pipeline = SDL_CreateGPUGraphicsPipeline(device, &ci);
    if (pipeline == NULL) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    *out_pipeline = pipeline;
    return ENGINE_RESULT_OK;
}

void sdl_gpu_pipeline_destroy(SDL_GPUDevice *device, SDL_GPUGraphicsPipeline *pipeline)
{
    if (device != NULL && pipeline != NULL) {
        SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
    }
}
