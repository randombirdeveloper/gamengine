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

static void dispatch_draw_cmd(
    SDL_GPURenderPass *pass,
    SdlGpuResources *res,
    SdlGpuPipelineCache *pc,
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
    } else if (cmd->type == RHI_CMD_DRAW) {
        SDL_DrawGPUPrimitives(pass, cmd->as.draw.vertex_count, cmd->as.draw.instance_count, cmd->as.draw.first_vertex, cmd->as.draw.first_instance);
    } else if (cmd->type == RHI_CMD_DRAW_INDEXED) {
        SDL_DrawGPUIndexedPrimitives(pass, cmd->as.draw_indexed.index_count, cmd->as.draw_indexed.instance_count, cmd->as.draw_indexed.first_index, cmd->as.draw_indexed.vertex_offset, cmd->as.draw_indexed.first_instance);
    }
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
    SDL_GPURenderPass *current_pass = NULL;
    for (uint32_t i = SDL_GPU_CMD_INDEX_ZERO; i < cmd_list->command_count; i += SDL_GPU_CMD_INDEX_STEP) {
        const RhiCommand *cmd = &cmd_list->commands[i];
        if (cmd->type == RHI_CMD_BEGIN_RENDER_PASS) {
            SDL_GPUColorTargetInfo targets[SDL_GPU_MAX_COLOR_TARGETS];
            uint32_t target_count = SDL_GPU_CMD_COUNT_ZERO;
            translate_color_targets(&cmd->as.begin_pass, resources, swapchain, targets, &target_count);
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
            dispatch_draw_cmd(current_pass, resources, pipeline_cache, cmd);
        }
    }
    if (current_pass != NULL) {
        SDL_EndGPURenderPass(current_pass);
    }
    if (!SDL_SubmitGPUCommandBuffer(cb)) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    return ENGINE_RESULT_OK;
}
