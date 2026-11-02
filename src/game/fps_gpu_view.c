#include "game/fps_gpu_view.h"
#include <string.h>
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_view_hud.h"

EngineResult fps_gpu_view_create(Allocator *allocator, RhiDevice *device, VfsContext *vfs, FpsGpuView **out_view)
{
    if (out_view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_view = NULL;
    if (allocator == NULL || device == NULL || vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsGpuView *view = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(*view), _Alignof(FpsGpuView), (void **)&view);
    if (status != ENGINE_RESULT_OK) { return status; }
    view->allocator = allocator;
    view->device = device;
    view->pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->hud_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->depth = RHI_TEXTURE_HANDLE_INVALID;
    view->hud = RHI_TEXTURE_HANDLE_INVALID;
    view->sampler = RHI_SAMPLER_HANDLE_INVALID;
    for (uint32_t index = U32_ZERO; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        view->meshes[index].vertices = RHI_BUFFER_HANDLE_INVALID;
        view->meshes[index].indices = RHI_BUFFER_HANDLE_INVALID;
    }
    status = rhi_cmd_list_init(&view->commands, allocator, RHI_MAX_RECORDED_COMMANDS);
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_assets_init(view, vfs); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_wait_idle(view->device); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_gpu_view_destroy(view));
        return status;
    }
    *out_view = view;
    return ENGINE_RESULT_OK;
}

static EngineResult begin_pass(FpsGpuView *view, RhiTextureHandle target, bool clear_color, bool depth)
{
    RhiRenderPassDesc desc = {0};
    desc.color_attachment_count = U32_ONE;
    desc.color_attachments[INDEX_FIRST].texture = target;
    desc.color_attachments[INDEX_FIRST].load_op = clear_color ? RHI_LOAD_OP_CLEAR : RHI_LOAD_OP_LOAD;
    desc.color_attachments[INDEX_FIRST].store_op = RHI_STORE_OP_STORE;
    desc.has_depth_stencil = depth;
    desc.depth_stencil_attachment.texture = view->depth;
    desc.depth_stencil_attachment.load_op = RHI_LOAD_OP_CLEAR;
    desc.depth_stencil_attachment.store_op = RHI_STORE_OP_STORE;
    desc.depth_stencil_attachment.clear_depth = FPS_F32_ONE;
    EngineResult status = rhi_cmd_begin_render_pass(&view->commands, &desc);
    RhiViewport viewport = {FPS_F32_ZERO, FPS_F32_ZERO, (float)view->width, (float)view->height, FPS_F32_ZERO, FPS_F32_ONE};
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_set_viewport(&view->commands, &viewport); }
    if (status == ENGINE_RESULT_OK && depth) { status = rhi_cmd_bind_pipeline(&view->commands, view->pipeline); }
    return status;
}

static EngineResult record_frame(FpsGpuView *view, const FpsGame *game, RhiTextureHandle target)
{
    rhi_cmd_list_reset(&view->commands);
    EngineResult status = begin_pass(view, target, true, true);
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_world(view, game); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    if (status == ENGINE_RESULT_OK) { status = begin_pass(view, target, false, true); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_weapon(view, game); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    if (status == ENGINE_RESULT_OK) { status = begin_pass(view, target, false, false); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_hud(view, game); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    return status;
}

EngineResult fps_gpu_view_render(FpsGpuView *view, const FpsGame *game)
{
    if (view == NULL || game == NULL || game->monster_count > FPS_MONSTER_MAX_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    RhiFrameInfo frame = {0};
    EngineResult status = rhi_device_begin_frame(view->device, &frame);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (!frame.is_renderable) { return rhi_device_end_frame(view->device); }
    status = fps_gpu_assets_resize(view, frame.width, frame.height);
    if (status == ENGINE_RESULT_OK) {
        memset(view->hud_pixels, BYTE_ZERO, (size_t)view->width * view->height * sizeof(uint32_t));
        fps_view_hud_draw_crosshair(view->hud_pixels, view->width, view->height, false);
        fps_view_hud_draw_status(view->hud_pixels, view->width, view->height,
            &game->player, &game->weapons, game->score, game->kill_count);
        fps_view_hud_draw_banner(view->hud_pixels, view->width, view->height, game->is_victory, game->is_game_over);
        if (game->is_paused) { fps_view_hud_draw_pause_menu(view->hud_pixels, view->width, view->height); }
        status = rhi_device_update_texture(view->device, view->hud, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
            view->width, view->height, view->hud_pixels, (size_t)view->width * sizeof(uint32_t));
    }
    RhiTextureHandle target = RHI_TEXTURE_HANDLE_INVALID;
    uint32_t width = U32_ZERO;
    uint32_t height = U32_ZERO;
    if (status == ENGINE_RESULT_OK) { status = rhi_device_acquire_swapchain_texture(view->device, &target, &width, &height); }
    if (status == ENGINE_RESULT_OK) { status = record_frame(view, game, target); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_submit_command_list(view->device, &view->commands); }
    EngineResult end_status = rhi_device_end_frame(view->device);
    return status == ENGINE_RESULT_OK ? end_status : status;
}

EngineResult fps_gpu_view_destroy(FpsGpuView *view)
{
    if (view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    engine_result_ignore(rhi_device_wait_idle(view->device));
    for (uint32_t index = U32_ZERO; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        engine_result_ignore(mesh_gpu_release(view->device, &view->meshes[index]));
    }
    if (rhi_pipeline_handle_is_valid(view->pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->hud_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->hud_pipeline)); }
    if (rhi_texture_handle_is_valid(view->depth)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->depth)); }
    if (rhi_texture_handle_is_valid(view->hud)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->hud)); }
    if (rhi_sampler_handle_is_valid(view->sampler)) { engine_result_ignore(rhi_device_destroy_sampler(view->device, view->sampler)); }
    engine_result_ignore(rhi_cmd_list_cleanup(&view->commands));
    if (view->hud_pixels != NULL) {
        engine_result_ignore(allocator_free(view->allocator, view->hud_pixels, (size_t)view->width * view->height * sizeof(uint32_t)));
    }
    return allocator_free(view->allocator, view, sizeof(*view));
}
