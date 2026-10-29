#include "renderer/passes_3d/forward_lit_pass.h"
#include <string.h>

ENGINE_NODISCARD EngineResult forward_lit_pass_init(
    ForwardLitPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const ForwardLitPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(ForwardLitPass));
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->color_target = desc->color_target;
    pass->depth_target = desc->depth_target;
    pass->ambient_color = desc->ambient_color;
    pass->ambient_intensity = desc->ambient_intensity;
    pass->enabled = true;
    pass->vtable.prepare = forward_lit_pass_prepare;
    pass->vtable.execute = forward_lit_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult forward_lit_pass_cleanup(
    ForwardLitPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(ForwardLitPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult forward_lit_pass_set_ambient(
    ForwardLitPass *pass,
    Vec3 ambient_color,
    float ambient_intensity)
{
    if (pass == NULL || ambient_intensity < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->ambient_color = ambient_color;
    pass->ambient_intensity = ambient_intensity;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult forward_lit_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    ForwardLitPass *pass = (ForwardLitPass *)self;
    if (pass == NULL || ctx == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled) {
        return ENGINE_RESULT_OK;
    }
    RenderDrawCommand cmd = {
        .sort_key = render_key_build(
            (uint8_t)FORWARD_LIT_LAYER,
            (uint8_t)RENDER_TRANSLUCENCY_OPAQUE,
            (uint16_t)PASSES_3D_U32_ZERO,
            PASSES_3D_U32_ZERO,
            (uint16_t)PASSES_3D_U32_ZERO),
        .material_id = PASSES_3D_U32_ZERO,
        .user_data = pass
    };
    return render_queue_push(ctx->queue, &cmd);
}

ENGINE_NODISCARD EngineResult forward_lit_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    ForwardLitPass *pass = (ForwardLitPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled) {
        return ENGINE_RESULT_OK;
    }

    RhiRenderPassDesc pass_desc = {
        .color_attachments = {
            {
                .texture = pass->color_target,
                .load_op = RHI_LOAD_OP_LOAD,
                .store_op = RHI_STORE_OP_STORE
            }
        },
        .color_attachment_count = PASSES_3D_U32_ONE,
        .has_depth_stencil = true,
        .depth_stencil_attachment = {
            .texture = pass->depth_target,
            .load_op = RHI_LOAD_OP_LOAD,
            .store_op = RHI_STORE_OP_STORE,
            .clear_depth = PASSES_3D_CLEAR_DEPTH_ONE,
            .clear_stencil = (uint8_t)PASSES_3D_CLEAR_STENCIL_ZERO
        }
    };

    EngineResult res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) {
        return res;
    }

    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline))) {
        pass->draw_call_count += PASSES_3D_U32_ONE;
    }

    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

const RenderPassVTable *forward_lit_pass_get_vtable(
    const ForwardLitPass *pass)
{
    return pass != NULL ? &pass->vtable : NULL;
}

uint32_t forward_lit_pass_get_draw_call_count(
    const ForwardLitPass *pass)
{
    return pass != NULL ? pass->draw_call_count : PASSES_3D_U32_ZERO;
}
