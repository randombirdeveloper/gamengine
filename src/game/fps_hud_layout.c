#include "game/fps_hud_layout.h"
#include <string.h>
#include "core/core_defs.h"

bool fps_hud_rects_overlap(UiRect r1, UiRect r2)
{
    if (r1.x + r1.width <= r2.x + FPS_HUD_LAYOUT_EPSILON ||
        r2.x + r2.width <= r1.x + FPS_HUD_LAYOUT_EPSILON) {
        return false;
    }
    if (r1.y + r1.height <= r2.y + FPS_HUD_LAYOUT_EPSILON ||
        r2.y + r2.height <= r1.y + FPS_HUD_LAYOUT_EPSILON) {
        return false;
    }
    return true;
}

ENGINE_NODISCARD EngineResult fps_hud_layout_compute(
    const FpsUiTheme *theme, float screen_w, float screen_h, FpsHudLayout *out_layout)
{
    if (out_layout == NULL || screen_w < FPS_HUD_MIN_SCREEN_DIM || screen_h < FPS_HUD_MIN_SCREEN_DIM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_layout, (int)INDEX_FIRST, sizeof(FpsHudLayout));

    uint32_t profile = fps_ui_theme_resolve_profile(theme, screen_h);
    float margin = fps_ui_theme_get_margin(theme, profile);
    float scale = fps_ui_theme_get_scale(theme, profile);
    float pad = theme != NULL ? theme->widget_padding : FPS_UI_DEFAULT_WIDGET_PAD;
    float gap = theme != NULL ? theme->gap_spacing : FPS_UI_DEFAULT_GAP_SPACING;

    out_layout->profile = profile;
    out_layout->safe_margin = margin;
    out_layout->scale = scale;

    float status_w = FPS_HUD_STATUS_BASE_W * scale;
    float status_h = FPS_HUD_STATUS_BASE_H * scale;
    if (status_w < FPS_HUD_MIN_STATUS_W) status_w = FPS_HUD_MIN_STATUS_W;
    if (status_h < FPS_HUD_MIN_STATUS_H) status_h = FPS_HUD_MIN_STATUS_H;

    float weapon_w = FPS_HUD_WEAPON_BASE_W * scale;
    float weapon_h = FPS_HUD_WEAPON_BASE_H * scale;
    if (weapon_w < FPS_HUD_MIN_WEAPON_W) weapon_w = FPS_HUD_MIN_WEAPON_W;
    if (weapon_h < FPS_HUD_MIN_WEAPON_H) weapon_h = FPS_HUD_MIN_WEAPON_H;

    float header_w = FPS_HUD_HEADER_BASE_W * scale;
    float header_h = FPS_HUD_HEADER_BASE_H * scale;

    float tooltip_w = FPS_HUD_TOOLTIP_BASE_W * scale;
    float tooltip_h = FPS_HUD_TOOLTIP_BASE_H * scale;

    float cross_dim = FPS_HUD_CROSSHAIR_BASE_DIM * scale;

    out_layout->status_rect = (UiRect){ margin, screen_h - margin - status_h, status_w, status_h };
    out_layout->weapon_rect = (UiRect){ screen_w - margin - weapon_w, screen_h - margin - weapon_h, weapon_w, weapon_h };
    out_layout->header_rect = (UiRect){ margin, margin, header_w, header_h };
    out_layout->crosshair_rect = (UiRect){
        (screen_w - cross_dim) * FPS_HUD_LAYOUT_F32_HALF,
        (screen_h - cross_dim) * FPS_HUD_LAYOUT_F32_HALF,
        cross_dim, cross_dim
    };

    float available_bottom_w = screen_w - (margin * FPS_HUD_BAR_BASE_H) - status_w - weapon_w;
    if (available_bottom_w < tooltip_w + gap) {
        float tool_y = screen_h - margin - status_h - gap - tooltip_h;
        out_layout->tooltip_rect = (UiRect){ (screen_w - tooltip_w) * FPS_HUD_LAYOUT_F32_HALF, tool_y, tooltip_w, tooltip_h };
    } else {
        float tool_y = screen_h - margin - tooltip_h;
        out_layout->tooltip_rect = (UiRect){ (screen_w - tooltip_w) * FPS_HUD_LAYOUT_F32_HALF, tool_y, tooltip_w, tooltip_h };
    }

    float bar_w = (status_w - (pad * FPS_HUD_LAYOUT_F32_HALF * FPS_HUD_STATUS_BASE_H));
    if (bar_w < FPS_HUD_BAR_BASE_W * scale) bar_w = status_w - pad;
    out_layout->health_bar_rect = (UiRect){
        out_layout->status_rect.x + pad,
        out_layout->status_rect.y + status_h - pad - (FPS_HUD_BAR_BASE_H * scale),
        bar_w, FPS_HUD_BAR_BASE_H * scale
    };
    out_layout->health_num_rect = (UiRect){
        out_layout->status_rect.x + pad,
        out_layout->status_rect.y + pad,
        FPS_HUD_HP_NUM_W * scale, (status_h - pad) * FPS_HUD_LAYOUT_F32_HALF
    };
    out_layout->stance_rect = (UiRect){
        out_layout->health_num_rect.x + out_layout->health_num_rect.width + gap,
        out_layout->status_rect.y + pad,
        FPS_HUD_HP_NUM_W * scale, out_layout->health_num_rect.height
    };
    out_layout->noise_bar_rect = (UiRect){
        out_layout->stance_rect.x + out_layout->stance_rect.width + gap,
        out_layout->status_rect.y + pad,
        FPS_HUD_NOISE_BAR_BASE_W * scale, FPS_HUD_NOISE_BAR_BASE_H * scale
    };

    out_layout->weapon_name_rect = (UiRect){
        out_layout->weapon_rect.x + pad,
        out_layout->weapon_rect.y + pad,
        weapon_w - (pad * FPS_HUD_LAYOUT_F32_HALF * FPS_HUD_STATUS_BASE_H),
        (weapon_h - pad) * FPS_HUD_LAYOUT_F32_HALF
    };
    out_layout->ammo_mag_rect = (UiRect){
        out_layout->weapon_rect.x + pad,
        out_layout->weapon_rect.y + (weapon_h * FPS_HUD_LAYOUT_F32_HALF),
        FPS_HUD_AMMO_COL_W * scale,
        (weapon_h - pad) * FPS_HUD_LAYOUT_F32_HALF
    };
    out_layout->ammo_reserve_rect = (UiRect){
        out_layout->ammo_mag_rect.x + out_layout->ammo_mag_rect.width + gap,
        out_layout->weapon_rect.y + (weapon_h * FPS_HUD_LAYOUT_F32_HALF),
        FPS_HUD_AMMO_COL_W * scale,
        (weapon_h - pad) * FPS_HUD_LAYOUT_F32_HALF
    };

    out_layout->tooltip_keycap_rect = (UiRect){
        out_layout->tooltip_rect.x + pad,
        out_layout->tooltip_rect.y + pad,
        FPS_HUD_AMMO_COL_W * scale,
        tooltip_h - (pad * FPS_HUD_LAYOUT_F32_HALF * FPS_HUD_STATUS_BASE_H)
    };
    out_layout->tooltip_action_rect = (UiRect){
        out_layout->tooltip_keycap_rect.x + out_layout->tooltip_keycap_rect.width + gap,
        out_layout->tooltip_rect.y + pad,
        tooltip_w - out_layout->tooltip_keycap_rect.width - (pad * FPS_HUD_STATUS_BASE_H),
        out_layout->tooltip_keycap_rect.height
    };

    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult fps_hud_layout_validate_no_overlap(
    const FpsHudLayout *l, float screen_w, float screen_h)
{
    if (l == NULL || screen_w <= FPS_HUD_LAYOUT_EPSILON || screen_h <= FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (l->status_rect.x < l->safe_margin - FPS_HUD_LAYOUT_EPSILON ||
        l->status_rect.y + l->status_rect.height > screen_h - l->safe_margin + FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (l->weapon_rect.x + l->weapon_rect.width > screen_w - l->safe_margin + FPS_HUD_LAYOUT_EPSILON ||
        l->weapon_rect.y + l->weapon_rect.height > screen_h - l->safe_margin + FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (l->header_rect.x < l->safe_margin - FPS_HUD_LAYOUT_EPSILON ||
        l->header_rect.y < l->safe_margin - FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (fps_hud_rects_overlap(l->status_rect, l->weapon_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->status_rect, l->tooltip_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->weapon_rect, l->tooltip_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->status_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->weapon_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->tooltip_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;

    return ENGINE_RESULT_OK;
}
