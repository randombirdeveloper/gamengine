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
    float raw_pad = theme != NULL ? theme->widget_padding : FPS_UI_DEFAULT_WIDGET_PAD;
    float raw_gap = theme != NULL ? theme->gap_spacing : FPS_UI_DEFAULT_GAP_SPACING;
    float pad = raw_pad * FPS_HUD_PAD_FACTOR * scale;
    float gap = raw_gap * FPS_HUD_GAP_FACTOR * scale;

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

    float loadout_w = FPS_HUD_LOADOUT_BASE_W * scale;
    float loadout_h = FPS_HUD_LOADOUT_BASE_H * scale;
    float card_gap = FPS_HUD_LOADOUT_CARD_GAP * scale;
    float card_w = (loadout_w - card_gap) * FPS_HUD_LAYOUT_F32_HALF;

    float minimap_dim = FPS_HUD_MINIMAP_BASE_DIM * scale;

    float tooltip_w = FPS_HUD_TOOLTIP_BASE_W * scale;
    float max_tooltip_w = screen_w - (margin * FPS_HUD_LAYOUT_F32_TWO);
    if (tooltip_w > max_tooltip_w) { tooltip_w = max_tooltip_w; }
    float tooltip_h = FPS_HUD_TOOLTIP_BASE_H * scale;

    float cross_dim = FPS_HUD_CROSSHAIR_BASE_DIM * scale;

    out_layout->status_rect = (UiRect){ margin, screen_h - margin - status_h, status_w, status_h };
    out_layout->weapon_rect = (UiRect){ screen_w - margin - weapon_w, screen_h - margin - weapon_h, weapon_w, weapon_h };
    out_layout->header_rect = (UiRect){ margin, margin, header_w, header_h };
    out_layout->loadout_rect = (UiRect){ (screen_w - loadout_w) * FPS_HUD_LAYOUT_F32_HALF, margin, loadout_w, loadout_h };
    out_layout->loadout_card_rects[U32_ZERO] = (UiRect){ out_layout->loadout_rect.x, margin, card_w, loadout_h };
    out_layout->loadout_card_rects[U32_ONE] = (UiRect){ out_layout->loadout_rect.x + card_w + card_gap, margin, card_w, loadout_h };
    out_layout->minimap_rect = (UiRect){ screen_w - margin - minimap_dim, margin, minimap_dim, minimap_dim };
    out_layout->crosshair_rect = (UiRect){
        (screen_w - cross_dim) * FPS_HUD_LAYOUT_F32_HALF,
        (screen_h - cross_dim) * FPS_HUD_LAYOUT_F32_HALF,
        cross_dim, cross_dim
    };

    float available_bottom_w = screen_w - (margin * FPS_HUD_LAYOUT_F32_TWO) - status_w - weapon_w - (gap * FPS_HUD_LAYOUT_F32_TWO);
    if (available_bottom_w < tooltip_w + gap) {
        float tool_y = screen_h - margin - status_h - gap - tooltip_h;
        out_layout->tooltip_rect = (UiRect){ (screen_w - tooltip_w) * FPS_HUD_LAYOUT_F32_HALF, tool_y, tooltip_w, tooltip_h };
    } else {
        float tool_y = screen_h - margin - tooltip_h;
        out_layout->tooltip_rect = (UiRect){ (screen_w - tooltip_w) * FPS_HUD_LAYOUT_F32_HALF, tool_y, tooltip_w, tooltip_h };
    }

    float status_inner_w = status_w - (pad * FPS_HUD_LAYOUT_F32_TWO);
    float row_h = FPS_HUD_ROW_BASE_H * scale;
    float bar_h = FPS_HUD_BAR_BASE_H * scale;
    float armor_h = FPS_HUD_ARMOR_BAR_BASE_H * scale;
    float armor_gap = FPS_HUD_ARMOR_BAR_GAP * scale;
    float hp_bar_h = bar_h - armor_h - armor_gap;
    if (hp_bar_h < FPS_HUD_LAYOUT_F32_TWO) { hp_bar_h = FPS_HUD_LAYOUT_F32_TWO; }
    out_layout->health_bar_rect = (UiRect){
        out_layout->status_rect.x + pad,
        out_layout->status_rect.y + status_h - pad - bar_h,
        status_inner_w, hp_bar_h
    };
    out_layout->armor_bar_rect = (UiRect){
        out_layout->status_rect.x + pad,
        out_layout->health_bar_rect.y + hp_bar_h + armor_gap,
        status_inner_w, armor_h
    };
    out_layout->health_num_rect = (UiRect){
        out_layout->status_rect.x + pad,
        out_layout->status_rect.y + pad,
        FPS_HUD_HP_NUM_W * scale, status_h - pad * FPS_HUD_LAYOUT_F32_TWO - bar_h
    };
    out_layout->stance_rect = (UiRect){
        out_layout->health_num_rect.x + out_layout->health_num_rect.width + gap,
        out_layout->status_rect.y + pad,
        FPS_HUD_STANCE_COL_W * scale, row_h
    };
    float noise_w = status_inner_w - out_layout->health_num_rect.width - out_layout->stance_rect.width - (gap * FPS_HUD_LAYOUT_F32_TWO);
    out_layout->noise_bar_rect = (UiRect){
        out_layout->stance_rect.x + out_layout->stance_rect.width + gap,
        out_layout->status_rect.y + pad,
        noise_w, row_h
    };

    float weapon_inner_w = weapon_w - (pad * FPS_HUD_LAYOUT_F32_TWO);
    out_layout->weapon_name_rect = (UiRect){
        out_layout->weapon_rect.x + pad,
        out_layout->weapon_rect.y + pad,
        weapon_inner_w, row_h
    };

    float ammo_height = (weapon_h - pad * FPS_HUD_LAYOUT_F32_TWO) * FPS_HUD_LAYOUT_F32_HALF;
    float ammo_y = out_layout->weapon_rect.y + weapon_h - pad - ammo_height;
    float ammo_right = out_layout->weapon_rect.x + weapon_w - pad;
    float col_w = FPS_HUD_AMMO_COL_W * scale;

    out_layout->ammo_reserve_rect = (UiRect){
        ammo_right - col_w,
        ammo_y,
        col_w, ammo_height
    };
    out_layout->ammo_mag_rect = (UiRect){
        out_layout->ammo_reserve_rect.x - col_w - (gap * FPS_HUD_LAYOUT_F32_HALF),
        ammo_y,
        col_w, ammo_height
    };

    float tool_inner_w = tooltip_w - (pad * FPS_HUD_LAYOUT_F32_TWO);
    float key_w = FPS_HUD_TOOLTIP_KEY_W * scale;
    out_layout->tooltip_keycap_rect = (UiRect){
        out_layout->tooltip_rect.x + pad,
        out_layout->tooltip_rect.y + pad,
        key_w, tooltip_h - (pad * FPS_HUD_LAYOUT_F32_TWO)
    };
    out_layout->tooltip_action_rect = (UiRect){
        out_layout->tooltip_keycap_rect.x + key_w + gap,
        out_layout->tooltip_rect.y + pad,
        tool_inner_w - key_w - gap, tooltip_h - (pad * FPS_HUD_LAYOUT_F32_TWO)
    };

    return ENGINE_RESULT_OK;
}

static bool rect_contained_in(UiRect inner, UiRect outer)
{
    if (inner.x < outer.x - FPS_HUD_LAYOUT_EPSILON) return false;
    if (inner.y < outer.y - FPS_HUD_LAYOUT_EPSILON) return false;
    if (inner.x + inner.width > outer.x + outer.width + FPS_HUD_LAYOUT_EPSILON) return false;
    if (inner.y + inner.height > outer.y + outer.height + FPS_HUD_LAYOUT_EPSILON) return false;
    return true;
}

ENGINE_NODISCARD EngineResult fps_hud_layout_validate_no_overlap(
    const FpsHudLayout *l, float screen_w, float screen_h)
{
    if (l == NULL || screen_w < FPS_HUD_MIN_SCREEN_DIM || screen_h < FPS_HUD_MIN_SCREEN_DIM) {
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
    if (l->loadout_rect.x < l->safe_margin - FPS_HUD_LAYOUT_EPSILON ||
        l->loadout_rect.x + l->loadout_rect.width > screen_w - l->safe_margin + FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (l->minimap_rect.x + l->minimap_rect.width > screen_w - l->safe_margin + FPS_HUD_LAYOUT_EPSILON ||
        l->minimap_rect.y < l->safe_margin - FPS_HUD_LAYOUT_EPSILON) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (fps_hud_rects_overlap(l->status_rect, l->weapon_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->status_rect, l->tooltip_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->weapon_rect, l->tooltip_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->status_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->weapon_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->loadout_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->loadout_rect, l->minimap_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->header_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->loadout_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->minimap_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (fps_hud_rects_overlap(l->tooltip_rect, l->crosshair_rect)) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;

    if (!rect_contained_in(l->loadout_card_rects[U32_ZERO], l->loadout_rect) ||
        !rect_contained_in(l->loadout_card_rects[U32_ONE], l->loadout_rect) ||
        fps_hud_rects_overlap(l->loadout_card_rects[U32_ZERO], l->loadout_card_rects[U32_ONE])) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (!rect_contained_in(l->health_num_rect, l->status_rect) ||
        !rect_contained_in(l->stance_rect, l->status_rect) ||
        !rect_contained_in(l->noise_bar_rect, l->status_rect) ||
        !rect_contained_in(l->health_bar_rect, l->status_rect)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (fps_hud_rects_overlap(l->health_num_rect, l->stance_rect) ||
        fps_hud_rects_overlap(l->health_num_rect, l->noise_bar_rect) ||
        fps_hud_rects_overlap(l->stance_rect, l->noise_bar_rect) ||
        fps_hud_rects_overlap(l->health_num_rect, l->health_bar_rect) ||
        fps_hud_rects_overlap(l->stance_rect, l->health_bar_rect) ||
        fps_hud_rects_overlap(l->noise_bar_rect, l->health_bar_rect)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (!rect_contained_in(l->weapon_name_rect, l->weapon_rect) ||
        !rect_contained_in(l->ammo_mag_rect, l->weapon_rect) ||
        !rect_contained_in(l->ammo_reserve_rect, l->weapon_rect) ||
        fps_hud_rects_overlap(l->weapon_name_rect, l->ammo_mag_rect) ||
        fps_hud_rects_overlap(l->weapon_name_rect, l->ammo_reserve_rect) ||
        fps_hud_rects_overlap(l->ammo_mag_rect, l->ammo_reserve_rect)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (!rect_contained_in(l->tooltip_keycap_rect, l->tooltip_rect) ||
        !rect_contained_in(l->tooltip_action_rect, l->tooltip_rect) ||
        fps_hud_rects_overlap(l->tooltip_keycap_rect, l->tooltip_action_rect)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    return ENGINE_RESULT_OK;
}
