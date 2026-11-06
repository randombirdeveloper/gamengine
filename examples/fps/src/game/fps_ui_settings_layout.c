#include "game/fps_ui_settings_layout.h"
#include "core/core_defs.h"

EngineResult fps_ui_settings_layout(FpsUiSettingsView *view, float canvas_width, float canvas_height)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    view->canvas_width = canvas_width;
    view->canvas_height = canvas_height;
    if (canvas_width <= FLOAT_ZERO || canvas_height <= FLOAT_ZERO) return ENGINE_RESULT_OK;

    float card_width = FPS_SETTINGS_CARD_W > canvas_width ? canvas_width : FPS_SETTINGS_CARD_W;
    float card_height = FPS_SETTINGS_CARD_H > canvas_height ? canvas_height : FPS_SETTINGS_CARD_H;
    float card_x = (canvas_width - card_width) * FPS_SETTINGS_LAYOUT_HALF;
    float card_y = (canvas_height - card_height) * FPS_SETTINGS_LAYOUT_HALF;
    view->card_rect = (UiRect){ card_x, card_y, card_width, card_height };

    float tab_width = (card_width - (FPS_SETTINGS_CARD_PAD * FPS_SETTINGS_LAYOUT_TWO)) / (float)FPS_SETTINGS_TAB_COUNT;
    for (uint32_t tab_index = U32_ZERO; tab_index < FPS_SETTINGS_TAB_COUNT; tab_index += U32_ONE) {
        view->tab_rects[tab_index] = (UiRect){
            card_x + FPS_SETTINGS_CARD_PAD + ((float)tab_index * tab_width),
            card_y + FPS_SETTINGS_CARD_PAD,
            tab_width,
            FPS_SETTINGS_TAB_H
        };
    }

    float rows_y = card_y + FPS_SETTINGS_CARD_PAD + FPS_SETTINGS_TAB_H + FPS_SETTINGS_TABS_GAP;
    float bottom_y = card_y + card_height - FPS_SETTINGS_BOTTOM_BTN_H - FPS_SETTINGS_CARD_PAD;
    float row_step = FPS_SETTINGS_ROW_H + FPS_SETTINGS_ROW_GAP;
    float available_step = (bottom_y - rows_y - FPS_SETTINGS_ROW_GAP) / (float)(view->row_count > U32_ZERO ? view->row_count : U32_ONE);
    if (available_step < row_step) { row_step = available_step > FLOAT_ZERO ? available_step : FLOAT_ZERO; }
    float row_height = row_step > FPS_SETTINGS_ROW_GAP ? row_step - FPS_SETTINGS_ROW_GAP : FLOAT_ZERO;
    for (uint32_t row_index = U32_ZERO; row_index < view->row_count && row_index < FPS_SETTINGS_VIEW_MAX_ROWS; row_index += U32_ONE) {
        view->row_rects[row_index] = (UiRect){
            card_x + FPS_SETTINGS_CARD_PAD,
            rows_y + ((float)row_index * row_step),
            card_width - (FPS_SETTINGS_CARD_PAD * FPS_SETTINGS_LAYOUT_TWO),
            row_height
        };
    }

    view->back_btn_rect = (UiRect){
        card_x + FPS_SETTINGS_CARD_PAD,
        bottom_y,
        FPS_SETTINGS_BOTTOM_BTN_W,
        FPS_SETTINGS_BOTTOM_BTN_H
    };
    view->apply_btn_rect = (UiRect){
        card_x + card_width - FPS_SETTINGS_CARD_PAD - FPS_SETTINGS_BOTTOM_BTN_W,
        bottom_y,
        FPS_SETTINGS_BOTTOM_BTN_W,
        FPS_SETTINGS_BOTTOM_BTN_H
    };
    return ENGINE_RESULT_OK;
}

