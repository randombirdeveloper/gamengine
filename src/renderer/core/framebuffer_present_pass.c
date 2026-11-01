#include "renderer/core/framebuffer_present_pass.h"
#include <string.h>

static EngineResult create_or_recreate_sampler(FramebufferPresentPass *pass, bool use_linear)
{
    if (rhi_sampler_handle_is_valid(pass->sampler)) {
        engine_result_ignore(rhi_device_destroy_sampler(pass->rhi, pass->sampler));
        pass->sampler = RHI_SAMPLER_HANDLE_INVALID;
    }
    RhiSamplerDesc s_desc = {0};
    s_desc.min_filter = use_linear ? RHI_FILTER_MODE_LINEAR : RHI_FILTER_MODE_NEAREST;
    s_desc.mag_filter = use_linear ? RHI_FILTER_MODE_LINEAR : RHI_FILTER_MODE_NEAREST;
    s_desc.mipmap_mode = RHI_FILTER_MODE_NEAREST;
    s_desc.address_u = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    s_desc.address_v = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    s_desc.address_w = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    s_desc.max_anisotropy = FRAMEBUFFER_PRESENT_DEPTH_ONE;
    EngineResult res = rhi_device_create_sampler(pass->rhi, &s_desc, &pass->sampler);
    if (res == ENGINE_RESULT_OK) {
        pass->use_linear_filter = use_linear;
    }
    return res;
}

static EngineResult create_or_recreate_texture(FramebufferPresentPass *pass, uint32_t width, uint32_t height)
{
    if (rhi_texture_handle_is_valid(pass->texture)) {
        engine_result_ignore(rhi_device_destroy_texture(pass->rhi, pass->texture));
        pass->texture = RHI_TEXTURE_HANDLE_INVALID;
    }
    RhiTextureDesc t_desc = {0};
    t_desc.dimension = RHI_TEXTURE_DIMENSION_2D;
    t_desc.format = RHI_TEXTURE_FORMAT_RGBA8_UNORM;
    t_desc.usage_flags = RHI_TEXTURE_USAGE_SAMPLING;
    t_desc.width = width;
    t_desc.height = height;
    t_desc.layer_count = FRAMEBUFFER_PRESENT_INSTANCE_ONE;
    t_desc.mip_levels = FRAMEBUFFER_PRESENT_INSTANCE_ONE;
    t_desc.sample_count = FRAMEBUFFER_PRESENT_INSTANCE_ONE;
    EngineResult res = rhi_device_create_texture(pass->rhi, &t_desc, &pass->texture);
    if (res == ENGINE_RESULT_OK) {
        pass->current_width = width;
        pass->current_height = height;
    }
    return res;
}

EngineResult framebuffer_present_pass_init(
    FramebufferPresentPass *pass,
    Allocator *allocator,
    RhiDevice *rhi,
    const FramebufferPresentPassConfig *config)
{
    if (pass == NULL || allocator == NULL || rhi == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, FRAMEBUFFER_PRESENT_INDEX_ZERO, sizeof(*pass));
    pass->allocator = allocator;
    pass->rhi = rhi;
    bool use_linear = (config != NULL) ? config->use_linear_filter : false;
    uint32_t width = (config != NULL && config->width > FRAMEBUFFER_PRESENT_DIM_ZERO) ? config->width : FRAMEBUFFER_PRESENT_DEFAULT_WIDTH;
    uint32_t height = (config != NULL && config->height > FRAMEBUFFER_PRESENT_DIM_ZERO) ? config->height : FRAMEBUFFER_PRESENT_DEFAULT_HEIGHT;

    EngineResult res = create_or_recreate_sampler(pass, use_linear);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = create_or_recreate_texture(pass, width, height);
    if (res != ENGINE_RESULT_OK) {
        if (rhi_sampler_handle_is_valid(pass->sampler)) {
            engine_result_ignore(rhi_device_destroy_sampler(pass->rhi, pass->sampler));
        }
        return res;
    }
    pass->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult framebuffer_present_pass_cleanup(
    FramebufferPresentPass *pass)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->rhi != NULL) {
        if (rhi_texture_handle_is_valid(pass->texture)) {
            engine_result_ignore(rhi_device_destroy_texture(pass->rhi, pass->texture));
        }
        if (rhi_sampler_handle_is_valid(pass->sampler)) {
            engine_result_ignore(rhi_device_destroy_sampler(pass->rhi, pass->sampler));
        }
        if (rhi_pipeline_handle_is_valid(pass->pipeline)) {
            engine_result_ignore(rhi_device_destroy_pipeline(pass->rhi, pass->pipeline));
        }
    }
    memset(pass, FRAMEBUFFER_PRESENT_INDEX_ZERO, sizeof(*pass));
    return ENGINE_RESULT_OK;
}

EngineResult framebuffer_present_pass_set_filter(
    FramebufferPresentPass *pass,
    bool use_linear_filter)
{
    if (pass == NULL || pass->rhi == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return create_or_recreate_sampler(pass, use_linear_filter);
}

EngineResult framebuffer_present_pass_update_pixels(
    FramebufferPresentPass *pass,
    const uint32_t *pixels,
    uint32_t width,
    uint32_t height)
{
    if (pass == NULL || pass->rhi == NULL || pixels == NULL || width == FRAMEBUFFER_PRESENT_DIM_ZERO || height == FRAMEBUFFER_PRESENT_DIM_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (width != pass->current_width || height != pass->current_height || !rhi_texture_handle_is_valid(pass->texture)) {
        EngineResult res = create_or_recreate_texture(pass, width, height);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
    }
    size_t pitch = (size_t)width * sizeof(uint32_t);
    return rhi_device_update_texture(
        pass->rhi, pass->texture,
        FRAMEBUFFER_PRESENT_INDEX_ZERO, FRAMEBUFFER_PRESENT_INDEX_ZERO,
        FRAMEBUFFER_PRESENT_INDEX_ZERO, FRAMEBUFFER_PRESENT_INDEX_ZERO,
        width, height, pixels, pitch);
}

EngineResult framebuffer_present_pass_render(
    FramebufferPresentPass *pass,
    RhiCmdList *cmd_list,
    RhiTextureHandle target_texture,
    uint32_t target_width,
    uint32_t target_height)
{
    if (pass == NULL || cmd_list == NULL || target_width == FRAMEBUFFER_PRESENT_DIM_ZERO || target_height == FRAMEBUFFER_PRESENT_DIM_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiRenderPassDesc pass_desc = {0};
    pass_desc.color_attachment_count = FRAMEBUFFER_PRESENT_INSTANCE_ONE;
    pass_desc.color_attachments[FRAMEBUFFER_PRESENT_INDEX_ZERO].texture = target_texture;
    pass_desc.color_attachments[FRAMEBUFFER_PRESENT_INDEX_ZERO].load_op = RHI_LOAD_OP_DONT_CARE;
    pass_desc.color_attachments[FRAMEBUFFER_PRESENT_INDEX_ZERO].store_op = RHI_STORE_OP_STORE;

    EngineResult res = rhi_cmd_begin_render_pass(cmd_list, &pass_desc);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    RhiViewport vp = {
        .x = FRAMEBUFFER_PRESENT_DEPTH_ZERO,
        .y = FRAMEBUFFER_PRESENT_DEPTH_ZERO,
        .width = (float)target_width,
        .height = (float)target_height,
        .min_depth = FRAMEBUFFER_PRESENT_DEPTH_ZERO,
        .max_depth = FRAMEBUFFER_PRESENT_DEPTH_ONE
    };
    engine_result_ignore(rhi_cmd_set_viewport(cmd_list, &vp));
    RhiScissorRect sc = {
        .x = FRAMEBUFFER_PRESENT_INDEX_ZERO,
        .y = FRAMEBUFFER_PRESENT_INDEX_ZERO,
        .width = target_width,
        .height = target_height
    };
    engine_result_ignore(rhi_cmd_set_scissor(cmd_list, &sc));
    if (rhi_pipeline_handle_is_valid(pass->pipeline)) {
        engine_result_ignore(rhi_cmd_bind_pipeline(cmd_list, pass->pipeline));
    }
    if (rhi_texture_handle_is_valid(pass->texture)) {
        engine_result_ignore(rhi_cmd_bind_texture(cmd_list, FRAMEBUFFER_PRESENT_TEXTURE_SLOT, pass->texture));
    }
    if (rhi_sampler_handle_is_valid(pass->sampler)) {
        engine_result_ignore(rhi_cmd_bind_sampler(cmd_list, FRAMEBUFFER_PRESENT_SAMPLER_SLOT, pass->sampler));
    }
    engine_result_ignore(rhi_cmd_draw(
        cmd_list,
        FRAMEBUFFER_PRESENT_TRIANGLE_VERTICES,
        FRAMEBUFFER_PRESENT_INSTANCE_ONE,
        FRAMEBUFFER_PRESENT_INDEX_ZERO,
        FRAMEBUFFER_PRESENT_INDEX_ZERO));
    return rhi_cmd_end_render_pass(cmd_list);
}
