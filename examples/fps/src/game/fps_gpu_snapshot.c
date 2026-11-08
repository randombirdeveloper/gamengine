#include "game/fps_gpu_snapshot.h"
#include "game/fps_scenario.h"
#include "game/fps_gpu_snapshot_defs.h"
#include "game/fps_ui_renderer.h"
#include "debug/frame_snapshot.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_frame.h"
#include "game/fps_game_module_types.h"
#include "renderer/rhi/rhi_readback.h"
#include <math.h>
#include "game/fps_surface_query_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_ceiling_light.h"
#include "game/fps_build_fragments.h"
#include "math/scalar_ops.h"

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
    if (variant >= FPS_GPU_SNAPSHOT_THERMAL_FIRST && variant <= FPS_GPU_SNAPSHOT_THERMAL_LAST) {
        FpsRenderSnapshot *snapshot = &module->render_snapshot;
        snapshot->binoculars.state = FPS_BINOCULARS_STATE_ACTIVE;
        snapshot->binoculars.raise_blend = FPS_F32_ONE;
        snapshot->binoculars.thermal_mode = variant - FPS_GPU_SNAPSHOT_THERMAL_FIRST;
        snapshot->binoculars.zoom_factor = FPS_BINOCULARS_ZOOM_1X;
        snapshot->player.position = snapshot->hospital.rooms[INDEX_FIRST].center;
        snapshot->player.yaw_degrees = FPS_F32_ZERO;
        snapshot->player.pitch_degrees = FPS_F32_ZERO;
        snapshot->monster_count = U32_ONE;
        snapshot->monsters[INDEX_FIRST].position = snapshot->player.position;
        snapshot->monsters[INDEX_FIRST].position.z += FPS_GPU_SNAPSHOT_TARGET_DISTANCE;
        snapshot->monsters[INDEX_FIRST].yaw_degrees = FPS_HALF_TURN_DEG;
        snapshot->monsters[INDEX_FIRST].monster_kind = FPS_MONSTER_ZOMBIE;
    }
    if (variant == FPS_GPU_SNAPSHOT_SWITCH_ON || variant == FPS_GPU_SNAPSHOT_SWITCH_OFF) {
        FpsRenderSnapshot *snapshot = &module->render_snapshot;
        Vec3 position = snapshot->room_lights.switch_positions[INDEX_FIRST];
        Vec3 inward = vec3_normalize(vec3_sub(snapshot->hospital.rooms[INDEX_FIRST].center, position));
        inward.y = FPS_F32_ZERO;
        snapshot->player.position = vec3_add(position, vec3_scale(inward, FPS_F32_TWO));
        snapshot->player.position.y = FPS_F32_ZERO;
        Vec3 direction = vec3_sub(position, snapshot->player.position);
        snapshot->player.yaw_degrees = math_rad_to_deg_f32(atan2f(direction.x, direction.z));
        snapshot->player.pitch_degrees = math_rad_to_deg_f32(atan2f(snapshot->player.current_eye_height - position.y,
            sqrtf(direction.x * direction.x + direction.z * direction.z)));
        snapshot->room_lights.is_lit[INDEX_FIRST] = variant == FPS_GPU_SNAPSHOT_SWITCH_ON;
        snapshot->room_lights.ambient[INDEX_FIRST] = variant == FPS_GPU_SNAPSHOT_SWITCH_ON ?
            FPS_ROOM_LIGHT_LIT_AMBIENT : FPS_ROOM_LIGHT_DARK_AMBIENT;
        snapshot->focus = (FpsInteractionFocus){.has_focus = true, .is_available = true,
            .target_kind = FPS_FOCUS_TARGET_LIGHT_SWITCH, .action_kind = FPS_INTERACT_ACTION_LIGHT_TOGGLE,
            .target_index = U32_ZERO, .distance = FPS_F32_TWO};
        status = fps_interaction_tooltip_format(&snapshot->focus, module->gpu_view->action_map,
            module->gpu_view->i18n, &snapshot->tooltip);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (variant == FPS_GPU_SNAPSHOT_LAMP_LIT || variant == FPS_GPU_SNAPSHOT_LAMP_BROKEN) {
        FpsRenderSnapshot *snapshot = &module->render_snapshot;
        snapshot->player.position = snapshot->hospital.rooms[INDEX_FIRST].center;
        snapshot->player.position.z -= FPS_GPU_SNAPSHOT_TARGET_DISTANCE;
        Vec3 lamp = snapshot->room_lights.lamp_positions[INDEX_FIRST];
        float height = lamp.y - snapshot->player.current_eye_height;
        snapshot->player.yaw_degrees = FPS_F32_ZERO;
        snapshot->player.pitch_degrees = -math_rad_to_deg_f32(atan2f(height, FPS_GPU_SNAPSHOT_TARGET_DISTANCE));
        if (variant == FPS_GPU_SNAPSHOT_LAMP_BROKEN) {
            status = fps_ceiling_light_break(&snapshot->room_lights, U32_ZERO);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    if (variant >= FPS_GPU_SNAPSHOT_BUILD_PREVIEW && variant <= FPS_GPU_SNAPSHOT_BUILD_COLLAPSE) {
        FpsRenderSnapshot *snapshot = &module->render_snapshot;
        snapshot->player.position = snapshot->hospital.rooms[INDEX_FIRST].center;
        snapshot->player.position.y = FPS_F32_ZERO;
        snapshot->player.yaw_degrees = FPS_F32_ZERO;
        snapshot->player.pitch_degrees = FPS_F32_ZERO;
        snapshot->monster_count = U32_ZERO;
        snapshot->is_carrying_cube = variant == FPS_GPU_SNAPSHOT_BUILD_PREVIEW;
        snapshot->throwables.inventory[FPS_THROWABLE_KIND_ROCK] = snapshot->is_carrying_cube ? U32_ONE : U32_ZERO;
        if (!snapshot->is_carrying_cube) {
            Vec3 position = snapshot->player.position;
            position.z += FPS_GPU_SNAPSHOT_TARGET_DISTANCE;
            uint32_t index = U32_ZERO;
            status = fps_build_wall_spawn(&snapshot->build_walls, position, FPS_F32_ZERO, &index);
            if (status != ENGINE_RESULT_OK) { return status; }
            uint32_t damage = variant == FPS_GPU_SNAPSHOT_BUILD_COLLAPSE ? FPS_BUILD_WALL_MAX_HEALTH : FPS_GPU_SNAPSHOT_BUILD_DAMAGE;
            status = fps_build_wall_apply_damage(&snapshot->build_walls, index, damage, NULL);
            if (status == ENGINE_RESULT_OK) { status = fps_build_fragments_step(&snapshot->build_walls, FPS_GPU_SNAPSHOT_FRAGMENT_ELAPSED); }
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    if (variant >= FPS_GPU_SNAPSHOT_THERMAL_FIRST) {
        module->render_snapshot.camera_orientation = (Quat)CORE_ZERO_INIT;
    }
    FpsUiMenu *menu = module->gpu_view->ui_renderer != NULL ? &module->gpu_view->ui_renderer->menu : NULL;
    FpsUiMenu prior_menu = CORE_ZERO_INIT;
    if (menu != NULL) {
        prior_menu = *menu;
        if (variant != U32_ZERO) {
            static const FpsMenuScreen screens[] = {FPS_MENU_SCREEN_SHOP, FPS_MENU_SCREEN_PAUSE, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SAVE_SLOTS, FPS_MENU_SCREEN_SETTINGS, FPS_MENU_SCREEN_SETTINGS};
            FpsMenuScreen screen = variant >= FPS_GPU_SNAPSHOT_SHOP_VARIANT && variant <= FPS_GPU_SNAPSHOT_GRAPHICS_VARIANT ?
                screens[variant - FPS_GPU_SNAPSHOT_SHOP_VARIANT] : FPS_MENU_SCREEN_NONE;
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
