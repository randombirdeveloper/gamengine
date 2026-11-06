#include "game/fps_gpu_snapshot.h"
#include "game/fps_scenario.h"
#include "game/fps_gpu_snapshot_defs.h"
#include "game/fps_ui_renderer.h"
#include "debug/frame_snapshot.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_frame.h"
#include "game/fps_game_module_types.h"
#include "renderer/rhi/rhi_readback.h"

EngineResult fps_gpu_snapshot_save(FpsGpuView *view, const FpsRenderSnapshot *game, VfsContext *vfs,
    StringView uri, uint32_t width, uint32_t height)
{
    if (view == NULL || game == NULL || vfs == NULL || string_view_is_empty(uri) || width > INT32_MAX || height > INT32_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiFrameInfo active_frame = {0};
    if (rhi_device_get_frame_info(view->device, &active_frame) == ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    EngineResult status = fps_gpu_assets_resize(view, width, height);
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t bytes = SIZE_ZERO;
    status = memory_multiply_size_checked(width, height, &bytes);
    if (status == ENGINE_RESULT_OK) { status = memory_multiply_size_checked(bytes, sizeof(uint32_t), &bytes); }
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t *pixels = NULL;
    status = allocator_alloc(view->allocator, bytes, _Alignof(uint32_t), (void **)&pixels);
    if (status != ENGINE_RESULT_OK) { return status; }
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM, width, height,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET | RHI_TEXTURE_USAGE_SAMPLING};
    RhiTextureHandle target = RHI_TEXTURE_HANDLE_INVALID;
    status = rhi_device_create_texture(view->device, &desc, &target);
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_frame_prepare_hud(view, game); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_frame_record(view, game, target); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_submit_command_list(view->device, &view->commands); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_read_texture(view->device, target, pixels, bytes); }
    if (status == ENGINE_RESULT_OK) {
        status = frame_snapshot_save_bgra(view->allocator, vfs, uri, width, height, pixels, bytes);
    }
    engine_result_ignore(rhi_device_wait_idle(view->device));
    if (rhi_texture_handle_is_valid(target)) { engine_result_ignore(rhi_device_destroy_texture(view->device, target)); }
    engine_result_ignore(allocator_free(view->allocator, pixels, bytes));
    return status;
}

EngineResult fps_game_module_save_snapshot(FpsGameModule *module, StringView uri, uint32_t variant)
{
    if (module == NULL || module->gpu_view == NULL || module->game == NULL || module->window == NULL ||
        module->vfs == NULL || variant > FPS_GPU_SNAPSHOT_LAST_VARIANT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = fps_render_snapshot_capture(module->game, &module->render_snapshot);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (variant >= FPS_SCENARIO_FIRST_VARIANT && variant <= FPS_SCENARIO_LAST_VARIANT) {
        FpsScenario scenario = {0};
        FpsScenarioResult result = {0};
        status = fps_scenario_load(module->allocator, module->vfs, variant, &scenario);
        if (status == ENGINE_RESULT_OK) {
            FpsScenarioContext scn_ctx = {module->game, module->feedback, module->gpu_view};
            status = fps_scenario_run(&scn_ctx, &scenario, &result);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
        module->render_snapshot = result.snapshot;
    } else if (variant != U32_ZERO && variant < FPS_SCENARIO_FIRST_VARIANT) { module->render_snapshot.weapons.active_slot = variant - U32_ONE; }
    FpsUiMenu *menu = module->gpu_view->ui_renderer != NULL ? &module->gpu_view->ui_renderer->menu : NULL;
    FpsUiMenu prior_menu = CORE_ZERO_INIT;
    if (menu != NULL) {
        prior_menu = *menu;
        if (variant != U32_ZERO) {
            static const FpsMenuScreen screens[] = {FPS_MENU_SCREEN_SHOP, FPS_MENU_SCREEN_PAUSE, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SAVE_SLOTS, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SETTINGS};
            FpsMenuScreen screen = variant >= FPS_GPU_SNAPSHOT_SHOP_VARIANT ? screens[variant - FPS_GPU_SNAPSHOT_SHOP_VARIANT] : FPS_MENU_SCREEN_NONE;
            status = fps_ui_menu_set_screen(menu, screen);
            if (status == ENGINE_RESULT_OK && variant == FPS_GPU_SNAPSHOT_CONTROLS_VARIANT) {
                status = fps_ui_settings_view_set_tab(&menu->settings_view, FPS_SETTINGS_TAB_CONTROLS);
            }
            if (status == ENGINE_RESULT_OK && variant == FPS_GPU_SNAPSHOT_AUDIO_VARIANT) {
                status = fps_ui_settings_view_set_tab(&menu->settings_view, FPS_SETTINGS_TAB_AUDIO);
            }
            if (status == ENGINE_RESULT_OK && variant == FPS_GPU_SNAPSHOT_GRAPHICS_VARIANT) {
                status = fps_ui_settings_view_set_tab(&menu->settings_view, FPS_SETTINGS_TAB_GRAPHICS);
            }
            module->render_snapshot.is_paused = screen != FPS_MENU_SCREEN_NONE;
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_gpu_snapshot_save(module->gpu_view, &module->render_snapshot, module->vfs, uri,
            module->window->config.width, module->window->config.height);
    }
    if (menu != NULL) { *menu = prior_menu; }
    return status;
}
