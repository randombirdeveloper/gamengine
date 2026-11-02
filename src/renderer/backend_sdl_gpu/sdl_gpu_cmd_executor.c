#include "renderer/backend_sdl_gpu/sdl_gpu_cmd_executor.h"
#include <string.h>

static void translate_color_targets(
    const RhiRenderPassDesc *desc,
    SdlGpuResources *res,
    SdlGpuSwapchain *swapchain,
    SDL_GPUColorTargetInfo *targets,
    uint32_t *target_count)
{
    uint32_t count = desc->color_attachment_count;
    if (count > SDL_GPU_MAX_COLOR_TARGETS) {
        count = SDL_GPU_MAX_COLOR_TARGETS;
    }
    *target_count = count;
    for (uint32_t i = SDL_GPU_CMD_INDEX_ZERO; i < count; i += SDL_GPU_CMD_INDEX_STEP) {
        const RhiColorAttachment *att = &desc->color_attachments[i];
        SDL_GPUColorTargetInfo *tgt = &targets[i];
        memset(tgt, SDL_GPU_CMD_INDEX_ZERO, sizeof(*tgt));
        if (att->texture.slot_index == SDL_GPU_SWAPCHAIN_SLOT && swapchain != NULL) {
            tgt->texture = swapchain->swapchain_texture;
        } else if (res != NULL && att->texture.slot_index < SDL_GPU_BACKEND_MAX_TEXTURES) {
            tgt->texture = res->textures[att->texture.slot_index].texture;
        }
        tgt->mip_level = SDL_GPU_CMD_INDEX_ZERO;
        tgt->layer_or_depth_plane = SDL_GPU_CMD_INDEX_ZERO;
        tgt->clear_color.r = att->clear_color.r;
        tgt->clear_color.g = att->clear_color.g;
        tgt->clear_color.b = att->clear_color.b;
        tgt->clear_color.a = att->clear_color.a;
        tgt->load_op = (att->load_op == RHI_LOAD_OP_CLEAR) ? SDL_GPU_LOADOP_CLEAR :
                       (att->load_op == RHI_LOAD_OP_LOAD) ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE;
        tgt->store_op = (att->store_op == RHI_STORE_OP_STORE) ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
    }
}

static void translate_depth_target(
    const RhiRenderPassDesc *desc,
    SdlGpuResources *res,
    SDL_GPUDepthStencilTargetInfo *depth_target)
{
    memset(depth_target, SDL_GPU_CMD_INDEX_ZERO, sizeof(*depth_target));
    if (desc->has_depth_stencil && res != NULL) {
        const RhiDepthStencilAttachment *ds = &desc->depth_stencil_attachment;
        if (ds->texture.slot_index < SDL_GPU_BACKEND_MAX_TEXTURES) {
            depth_target->texture = res->textures[ds->texture.slot_index].texture;
        }
        depth_target->clear_depth = ds->clear_depth;
        depth_target->clear_stencil = ds->clear_stencil;
        depth_target->load_op = (ds->load_op == RHI_LOAD_OP_CLEAR) ? SDL_GPU_LOADOP_CLEAR :
                                (ds->load_op == RHI_LOAD_OP_LOAD) ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE;
        depth_target->store_op = (ds->store_op == RHI_STORE_OP_STORE) ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
    }
}

typedef struct SdlGpuPassBindings {
    SDL_GPUTexture *textures[SDL_GPU_MAX_COLOR_TARGETS];
    SDL_GPUSampler *samplers[SDL_GPU_MAX_COLOR_TARGETS];
} SdlGpuPassBindings;

static void dispatch_draw_cmd(
    SDL_GPURenderPass *pass,
    SdlGpuResources *res,
    SdlGpuPipelineCache *pc,
    SdlGpuPassBindings *bindings,
    const RhiCommand *cmd)
{
    if (pass == NULL) {
        return;
    }
    if (cmd->type == RHI_CMD_SET_VIEWPORT) {
        SDL_GPUViewport vp = {
            .x = cmd->as.viewport.x,
            .y = cmd->as.viewport.y,
            .w = cmd->as.viewport.width,
            .h = cmd->as.viewport.height,
            .min_depth = cmd->as.viewport.min_depth,
            .max_depth = cmd->as.viewport.max_depth
        };
        SDL_SetGPUViewport(pass, &vp);
        return;
    }
    if (cmd->type == RHI_CMD_SET_SCISSOR) {
        SDL_Rect rect = {
            .x = cmd->as.scissor.x,
            .y = cmd->as.scissor.y,
            .w = (int)cmd->as.scissor.width,
            .h = (int)cmd->as.scissor.height
        };
        SDL_SetGPUScissor(pass, &rect);
        return;
    }
    if (cmd->type == RHI_CMD_BIND_PIPELINE) {
        uint32_t slot = cmd->as.pipeline.slot_index;
        if (pc != NULL && slot < SDL_GPU_BACKEND_MAX_PIPELINES && pc->pipelines[slot].is_active) {
            SDL_BindGPUGraphicsPipeline(pass, pc->pipelines[slot].pipeline);
        }
    } else if (cmd->type == RHI_CMD_BIND_VERTEX_BUFFER) {
        uint32_t slot = cmd->as.bind_vertex.buffer.slot_index;
        if (res != NULL && slot < SDL_GPU_BACKEND_MAX_BUFFERS && res->buffers[slot].is_active) {
            SDL_GPUBufferBinding binding = {
                .buffer = res->buffers[slot].buffer,
                .offset = (Uint32)cmd->as.bind_vertex.offset_bytes
            };
            SDL_BindGPUVertexBuffers(pass, cmd->as.bind_vertex.slot, &binding, SDL_GPU_CMD_COUNT_ONE);
        }
    } else if (cmd->type == RHI_CMD_BIND_INDEX_BUFFER) {
        uint32_t slot = cmd->as.bind_index.buffer.slot_index;
        if (res != NULL && slot < SDL_GPU_BACKEND_MAX_BUFFERS && res->buffers[slot].is_active) {
            SDL_GPUBufferBinding binding = {
                .buffer = res->buffers[slot].buffer,
                .offset = (Uint32)cmd->as.bind_index.offset_bytes
            };
            SDL_GPUIndexElementSize el_size = (cmd->as.bind_index.index_size == RHI_INDEX_16BIT) ?
                SDL_GPU_INDEXELEMENTSIZE_16BIT : SDL_GPU_INDEXELEMENTSIZE_32BIT;
            SDL_BindGPUIndexBuffer(pass, &binding, el_size);
        }
    } else if (cmd->type == RHI_CMD_BIND_UNIFORM_BUFFER) {
        uint32_t slot = cmd->as.bind_uniform.buffer.slot_index;
        if (res != NULL && slot < SDL_GPU_BACKEND_MAX_BUFFERS && res->buffers[slot].is_active && res->buffers[slot].buffer != NULL) {
            SDL_BindGPUVertexStorageBuffers(pass, cmd->as.bind_uniform.slot, &res->buffers[slot].buffer, SDL_GPU_CMD_COUNT_ONE);
        }
    } else if (cmd->type == RHI_CMD_BIND_TEXTURE) {
        uint32_t slot = cmd->as.bind_texture.slot;
        uint32_t tex_idx = cmd->as.bind_texture.texture.slot_index;
        if (bindings != NULL && res != NULL && slot < SDL_GPU_MAX_COLOR_TARGETS && tex_idx < SDL_GPU_BACKEND_MAX_TEXTURES && res->textures[tex_idx].is_active) {
            bindings->textures[slot] = res->textures[tex_idx].texture;
            if (bindings->textures[slot] != NULL && bindings->samplers[slot] != NULL) {
                SDL_GPUTextureSamplerBinding ts = { bindings->textures[slot], bindings->samplers[slot] };
                SDL_BindGPUFragmentSamplers(pass, slot, &ts, SDL_GPU_CMD_COUNT_ONE);
            }
        }
    } else if (cmd->type == RHI_CMD_BIND_SAMPLER) {
        uint32_t slot = cmd->as.bind_sampler.slot;
        uint32_t smp_idx = cmd->as.bind_sampler.sampler.slot_index;
        if (bindings != NULL && res != NULL && slot < SDL_GPU_MAX_COLOR_TARGETS && smp_idx < SDL_GPU_BACKEND_MAX_SAMPLERS && res->samplers[smp_idx].is_active) {
            bindings->samplers[slot] = res->samplers[smp_idx].sampler;
            if (bindings->textures[slot] != NULL && bindings->samplers[slot] != NULL) {
                SDL_GPUTextureSamplerBinding ts = { bindings->textures[slot], bindings->samplers[slot] };
                SDL_BindGPUFragmentSamplers(pass, slot, &ts, SDL_GPU_CMD_COUNT_ONE);
            }
        }
    } else if (cmd->type == RHI_CMD_DRAW) {
        SDL_DrawGPUPrimitives(pass, cmd->as.draw.vertex_count, cmd->as.draw.instance_count, cmd->as.draw.first_vertex, cmd->as.draw.first_instance);
    } else if (cmd->type == RHI_CMD_DRAW_INDEXED) {
        SDL_DrawGPUIndexedPrimitives(pass, cmd->as.draw_indexed.index_count, cmd->as.draw_indexed.instance_count, cmd->as.draw_indexed.first_index, cmd->as.draw_indexed.vertex_offset, cmd->as.draw_indexed.first_instance);
    }
}

ENGINE_NODISCARD EngineResult sdl_gpu_cmd_executor_encode(
    SDL_GPUCommandBuffer *cb,
    SdlGpuResources *resources,
    SdlGpuPipelineCache *pipeline_cache,
    SdlGpuSwapchain *swapchain,
    const RhiCmdList *cmd_list)
{
    if (cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (cb == NULL) {
        return ENGINE_RESULT_OK;
    }
    SDL_GPURenderPass *current_pass = NULL;
    SdlGpuPassBindings bindings = {0};
    for (uint32_t i = SDL_GPU_CMD_INDEX_ZERO; i < cmd_list->command_count; i += SDL_GPU_CMD_INDEX_STEP) {
        const RhiCommand *cmd = &cmd_list->commands[i];
        if (cmd->type == RHI_CMD_PUSH_UNIFORMS) {
            if (cmd->as.push_uniforms.stage == RHI_SHADER_STAGE_VERTEX) {
                SDL_PushGPUVertexUniformData(cb, cmd->as.push_uniforms.slot, cmd->as.push_uniforms.data, cmd->as.push_uniforms.size_bytes);
            } else {
                SDL_PushGPUFragmentUniformData(cb, cmd->as.push_uniforms.slot, cmd->as.push_uniforms.data, cmd->as.push_uniforms.size_bytes);
            }
        } else if (cmd->type == RHI_CMD_BEGIN_RENDER_PASS) {
            memset(&bindings, SDL_GPU_CMD_INDEX_ZERO, sizeof(bindings));
            SDL_GPUColorTargetInfo targets[SDL_GPU_MAX_COLOR_TARGETS];
            uint32_t target_count = SDL_GPU_CMD_COUNT_ZERO;
            translate_color_targets(&cmd->as.begin_pass, resources, swapchain, targets, &target_count);
            if (target_count > SDL_GPU_CMD_COUNT_ZERO && targets[SDL_GPU_CMD_INDEX_ZERO].texture == NULL) {
                continue;
            }
            SDL_GPUDepthStencilTargetInfo depth_target;
            translate_depth_target(&cmd->as.begin_pass, resources, &depth_target);
            const SDL_GPUDepthStencilTargetInfo *p_depth = cmd->as.begin_pass.has_depth_stencil ? &depth_target : NULL;
            current_pass = SDL_BeginGPURenderPass(cb, targets, target_count, p_depth);
        } else if (cmd->type == RHI_CMD_END_RENDER_PASS) {
            if (current_pass != NULL) {
                SDL_EndGPURenderPass(current_pass);
                current_pass = NULL;
            }
        } else if (current_pass != NULL) {
            dispatch_draw_cmd(current_pass, resources, pipeline_cache, &bindings, cmd);
        }
    }
    if (current_pass != NULL) {
        SDL_EndGPURenderPass(current_pass);
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sdl_gpu_cmd_executor_execute(
    SDL_GPUDevice *device,
    SdlGpuResources *resources,
    SdlGpuPipelineCache *pipeline_cache,
    SdlGpuSwapchain *swapchain,
    const RhiCmdList *cmd_list)
{
    if (cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (device == NULL) {
        return ENGINE_RESULT_OK;
    }
    SDL_GPUCommandBuffer *cb = SDL_AcquireGPUCommandBuffer(device);
    if (cb == NULL) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    if (swapchain != NULL && swapchain->is_claimed && swapchain->swapchain_texture == NULL) {
        engine_result_ignore(sdl_gpu_swapchain_acquire_texture(
            swapchain, cb, &swapchain->swapchain_texture, &swapchain->width, &swapchain->height));
    }
    EngineResult enc_res = sdl_gpu_cmd_executor_encode(cb, resources, pipeline_cache, swapchain, cmd_list);
    if (enc_res != ENGINE_RESULT_OK) {
        SDL_CancelGPUCommandBuffer(cb);
        return enc_res;
    }
    if (!SDL_SubmitGPUCommandBuffer(cb)) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    if (swapchain != NULL) {
        swapchain->swapchain_texture = NULL;
    }
    return ENGINE_RESULT_OK;
}
