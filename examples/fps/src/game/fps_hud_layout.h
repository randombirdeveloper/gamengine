#ifndef GAME_FPS_HUD_LAYOUT_H
#define GAME_FPS_HUD_LAYOUT_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hud_layout_defs.h"
#include "game/fps_ui_theme.h"
#include "ui/ui_layout.h"

typedef struct FpsHudLayout {
    UiRect status_rect;
    UiRect weapon_rect;
    UiRect header_rect;
    UiRect loadout_rect;
    UiRect loadout_card_rects[FPS_HUD_LOADOUT_CARD_COUNT];
    UiRect minimap_rect;
    UiRect tooltip_rect;
    UiRect crosshair_rect;

    UiRect health_bar_rect;
    UiRect armor_bar_rect;
    UiRect health_num_rect;
    UiRect stance_rect;
    UiRect noise_bar_rect;

    UiRect weapon_name_rect;
    UiRect ammo_mag_rect;
    UiRect ammo_reserve_rect;

    UiRect tooltip_keycap_rect;
    UiRect tooltip_action_rect;

    float safe_margin;
    float scale;
    uint32_t profile;
} FpsHudLayout;

ENGINE_NODISCARD EngineResult fps_hud_layout_compute(
    const FpsUiTheme *theme,
    float screen_w,
    float screen_h,
    FpsHudLayout *out_layout);

ENGINE_NODISCARD EngineResult fps_hud_layout_validate_no_overlap(
    const FpsHudLayout *layout,
    float screen_w,
    float screen_h);

bool fps_hud_rects_overlap(
    UiRect r1,
    UiRect r2);

#endif
