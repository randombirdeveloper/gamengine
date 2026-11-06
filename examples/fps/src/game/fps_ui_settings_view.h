#ifndef GAME_FPS_UI_SETTINGS_VIEW_H
#define GAME_FPS_UI_SETTINGS_VIEW_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_settings.h"
#include "game/fps_settings_apply.h"
#include "game/fps_ui_settings_view_defs.h"
#include "input/input_action_map.h"
#include "platform/platform_events.h"
#include "ui/ui_defs.h"
#include "vfs/vfs_context.h"

typedef struct FpsUiSettingsView {
    FpsSettings current_settings;
    FpsSettings draft_settings;
    FpsSettingsTab active_tab;
    uint32_t selected_row;
    uint32_t controls_page;
    bool is_rebinding;
    bool is_dragging_slider;
    uint32_t slider_row;
    uint32_t rebind_action_index;
    UiRect card_rect;
    UiRect title_rect;
    UiRect status_rect;
    UiRect tab_rects[FPS_SETTINGS_TAB_COUNT];
    UiRect apply_btn_rect;
    UiRect back_btn_rect;
    UiRect row_rects[FPS_SETTINGS_VIEW_MAX_ROWS];
    uint32_t row_count;
    bool is_dirty;
    float canvas_width;
    float canvas_height;
} FpsUiSettingsView;

ENGINE_NODISCARD EngineResult fps_ui_settings_view_init(
    FpsUiSettingsView *view,
    const FpsSettings *initial_settings);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_layout(
    FpsUiSettingsView *view,
    float canvas_width,
    float canvas_height);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_set_tab(
    FpsUiSettingsView *view,
    FpsSettingsTab tab);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_nav_up(
    FpsUiSettingsView *view);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_nav_down(
    FpsUiSettingsView *view);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_adjust_left(
    FpsUiSettingsView *view);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_adjust_right(
    FpsUiSettingsView *view);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_activate(
    FpsUiSettingsView *view,
    bool *out_is_apply,
    bool *out_is_back);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_on_key(
    FpsUiSettingsView *view,
    PlatformScancode scancode,
    InputActionMap *map);

ENGINE_NODISCARD EngineResult fps_ui_settings_view_apply(
    FpsUiSettingsView *view,
    const InputActionMap *map,
    VfsContext *vfs,
    const FpsSettingsApplyContext *actx);

#endif
