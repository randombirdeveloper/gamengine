#include "game/fps_ui_settings_layout.h"
#include "core/core_defs.h"

EngineResult fps_ui_settings_layout(FpsUiSettingsView *view, float canvas_width, float canvas_height)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    view->canvas_width = canvas_width;
    view->canvas_height = canvas_height;
    if (canvas_width <= FLOAT_ZERO || canvas_height <= FLOAT_ZERO) return ENGINE_RESULT_OK;

    float card_width = FPS_SETTINGS_CARD_W > canvas_width * FPS_SETTINGS_SCREEN_SPAN ? canvas_width * FPS_SETTINGS_SCREEN_SPAN : FPS_SETTINGS_CARD_W;
    float card_height = FPS_SETTINGS_CARD_H > canvas_height * FPS_SETTINGS_SCREEN_HEIGHT ? canvas_height * FPS_SETTINGS_SCREEN_HEIGHT : FPS_SETTINGS_CARD_H;
    float scale = card_height / FPS_SETTINGS_CARD_H;
    if (scale < FPS_SETTINGS_MIN_LAYOUT_SCALE) { scale = FPS_SETTINGS_MIN_LAYOUT_SCALE; }
    float padding = FPS_SETTINGS_CARD_PAD * scale;
    float tab_height = FPS_SETTINGS_TAB_H * scale;
    float row_gap = FPS_SETTINGS_ROW_GAP * scale;
    float footer_height = FPS_SETTINGS_BOTTOM_BTN_H * scale;
    float footer_width = FPS_SETTINGS_BOTTOM_BTN_W * scale;
    float status_height = FPS_SETTINGS_ROW_H * scale;
    float card_x = (canvas_width - card_width) * FPS_SETTINGS_LAYOUT_HALF;
    float card_y = (canvas_height - card_height) * FPS_SETTINGS_LAYOUT_HALF;
    view->card_rect = (UiRect){ card_x, card_y, card_width, card_height };

    float title_height = card_height * FPS_SETTINGS_TITLE_SPACE;
    view->title_rect = (UiRect){card_x + padding, card_y + row_gap,
        card_width - padding * FPS_SETTINGS_LAYOUT_TWO, title_height};
    float tab_width = (card_width - (padding * FPS_SETTINGS_LAYOUT_TWO)) / (float)FPS_SETTINGS_TAB_COUNT;
    for (uint32_t tab_index = U32_ZERO; tab_index < FPS_SETTINGS_TAB_COUNT; tab_index += U32_ONE) {
        view->tab_rects[tab_index] = (UiRect){
            card_x + padding + ((float)tab_index * tab_width),
            card_y + title_height + padding,
            tab_width,
            tab_height
        };
    }

    float rows_y = card_y + title_height + padding + tab_height + (FPS_SETTINGS_TABS_GAP * scale);
    float bottom_y = card_y + card_height - footer_height - padding;
    float row_step = status_height + row_gap;
    float available_step = (bottom_y - status_height - rows_y - row_gap) / (float)(view->row_count > U32_ZERO ? view->row_count : U32_ONE);
    if (available_step < row_step) { row_step = available_step > FLOAT_ZERO ? available_step : FLOAT_ZERO; }
    float row_height = row_step > row_gap ? row_step - row_gap : FLOAT_ZERO;
    for (uint32_t row_index = U32_ZERO; row_index < view->row_count && row_index < FPS_SETTINGS_VIEW_MAX_ROWS; row_index += U32_ONE) {
        view->row_rects[row_index] = (UiRect){
            card_x + padding,
            rows_y + ((float)row_index * row_step),
            card_width - (padding * FPS_SETTINGS_LAYOUT_TWO),
            row_height
        };
    }

    view->status_rect = (UiRect){card_x + padding, bottom_y - status_height,
        card_width - padding * FPS_SETTINGS_LAYOUT_TWO, status_height};
    view->back_btn_rect = (UiRect){
        card_x + padding,
        bottom_y,
        footer_width,
        footer_height
    };
    view->apply_btn_rect = (UiRect){
        card_x + card_width - padding - footer_width,
        bottom_y,
        footer_width,
        footer_height
    };
    return ENGINE_RESULT_OK;
}

