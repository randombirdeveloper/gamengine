#include "renderer/passes_3d/shadow_depth_pass.h"
#include <string.h>

ENGINE_NODISCARD EngineResult shadow_depth_pass_init(
    ShadowDepthPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const ShadowDepthPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(ShadowDepthPass));
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->depth_target = desc->depth_target;
    pass->resolution = desc->resolution > PASSES_3D_U32_ZERO ? desc->resolution : PASSES_3D_DEFAULT_SHADOW_RES;
    pass->enabled = true;
    pass->light_view_proj = mat4_identity();
    pass->vtable.prepare = shadow_depth_pass_prepare;
    pass->vtable.execute = shadow_depth_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult shadow_depth_pass_cleanup(
    ShadowDepthPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(ShadowDepthPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult shadow_depth_pass_set_light(
    ShadowDepthPass *pass,
    Vec3 light_dir,
    const AABB3 *scene_bounds)
{
    if (pass == NULL || scene_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 center = aabb3_center(*scene_bounds);
    Vec3 half_ext = aabb3_half_extents(*scene_bounds);
    float extent = half_ext.x > half_ext.y ? half_ext.x : half_ext.y;
    if (half_ext.z > extent) {
        extent = half_ext.z;
    }
    if (extent <= PASSES_3D_FLOAT_ZERO) {
        extent = PASSES_3D_SHADOW_EXTENT;
    }

    Vec3 norm_dir = vec3_normalize(light_dir);
    Vec3 eye = vec3_sub(center, vec3_scale(norm_dir, PASSES_3D_SHADOW_DISTANCE));
    Vec3 up = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_UP_VECTOR_Y, PASSES_3D_FLOAT_ZERO);

    Mat4 view = mat4_look_at_rh(eye, center, up);
    Mat4 proj = mat4_ortho_rh_zo(-extent, extent, -extent, extent, PASSES_3D_SHADOW_NEAR, PASSES_3D_SHADOW_FAR);

    pass->light_view_proj = mat4_mul(proj, view);
    pass->light_frustum = frustum_from_view_proj(pass->light_view_proj);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult shadow_depth_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    ShadowDepthPass *pass = (ShadowDepthPass *)self;
    if (pass == NULL || ctx == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled) {
        return ENGINE_RESULT_OK;
    }
    RenderDrawCommand cmd = {
        .sort_key = render_key_build(
            (uint8_t)SHADOW_DEPTH_LAYER,
            (uint8_t)RENDER_TRANSLUCENCY_OPAQUE,
            (uint16_t)PASSES_3D_U32_ZERO,
            PASSES_3D_U32_ZERO,
            (uint16_t)PASSES_3D_U32_ZERO),
        .material_id = PASSES_3D_U32_ZERO,
        .user_data = pass
    };
    return render_queue_push(ctx->queue, &cmd);
}

ENGINE_NODISCARD EngineResult shadow_depth_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    ShadowDepthPass *pass = (ShadowDepthPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled) {
        return ENGINE_RESULT_OK;
    }

    RhiRenderPassDesc pass_desc = {
        .color_attachment_count = PASSES_3D_U32_ZERO,
        .has_depth_stencil = true,
        .depth_stencil_attachment = {
            .texture = pass->depth_target,
            .load_op = RHI_LOAD_OP_CLEAR,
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
        res = rhi_cmd_draw(ctx->cmd_list, SKYBOX_CUBE_VERTICES, PASSES_3D_U32_ONE, PASSES_3D_U32_ZERO, PASSES_3D_U32_ZERO);
        if (engine_result_is_ok(res)) {
            pass->draw_call_count += PASSES_3D_U32_ONE;
        }
    }

    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

const RenderPassVTable *shadow_depth_pass_get_vtable(
    const ShadowDepthPass *pass)
{
    return pass != NULL ? &pass->vtable : NULL;
}

uint32_t shadow_depth_pass_get_draw_call_count(
    const ShadowDepthPass *pass)
{
    return pass != NULL ? pass->draw_call_count : PASSES_3D_U32_ZERO;
}
