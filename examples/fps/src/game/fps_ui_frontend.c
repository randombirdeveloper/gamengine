#include "game/fps_ui_frontend.h"
#include <stdio.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hud_texts.h"
#include "game/fps_ui_frontend_defs.h"
#include "game/fps_ui_theme.h"

static StringView text(const FpsUiMenuDrawContext *context, const char *key)
{
    StringView value = string_view_from_cstr(key);
    if (context->i18n != NULL) { engine_result_ignore(i18n_get_text_by_key(context->i18n, string_view_from_cstr(key), &value)); }
    return value;
}

static EngineResult label(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context, FpsUiMenuTextDesc descriptor)
{
    descriptor.font = context->font_bold != NULL ? context->font_bold : context->font_regular;
    descriptor.texture = context->font_bold != NULL ? context->font_texture_bold : context->font_texture_regular;
    descriptor.shrink_to_fit = true;
    return fps_ui_menu_draw_text(menu, tree, &descriptor);
}

EngineResult fps_ui_frontend_layout(FpsUiMenu *menu, float width, float height)
{
    if (menu == NULL || !isfinite(width) || !isfinite(height) || width <= FLOAT_ZERO || height <= FLOAT_ZERO || menu->item_count > FPS_MENU_MAX_ITEMS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    menu->canvas_width = width;
    menu->canvas_height = height;
    menu->card_rect = (UiRect){FLOAT_ZERO, FLOAT_ZERO, width, height};
    bool landing = menu->active_screen == FPS_MENU_SCREEN_LANDING;
    float x = width * (landing ? FPS_FRONTEND_MARGIN : FPS_FRONTEND_PAUSE_X);
    float item_width = width * (landing ? FPS_FRONTEND_WIDTH : FPS_FRONTEND_PAUSE_WIDTH);
    for (uint32_t index = U32_ZERO; index < menu->item_count; index += U32_ONE) {
        menu->items[index].rect = (UiRect){x, height * (FPS_FRONTEND_BUTTON_Y + (float)index * FPS_FRONTEND_BUTTON_STEP),
            item_width, height * FPS_FRONTEND_BUTTON_HEIGHT};
        if (menu->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS) {
            if (menu->items[index].action == FPS_MENU_ACTION_BACK) {
                menu->items[index].rect = (UiRect){width * FPS_FRONTEND_MARGIN, height * FPS_FRONTEND_BACK_Y,
                    width * FPS_FRONTEND_BACK_WIDTH, height * FPS_FRONTEND_BUTTON_HEIGHT};
            } else {
                menu->items[index].rect = (UiRect){width * (FPS_FRONTEND_MARGIN + (float)index * FPS_FRONTEND_SLOT_STEP),
                    height * FPS_FRONTEND_SLOTS_Y, width * FPS_FRONTEND_SLOT_WIDTH, height * FPS_FRONTEND_SLOT_HEIGHT};
            }
        }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult background(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context, const FpsUiPalette *palette)
{
    UiRect screen = menu->card_rect;
    bool landing = menu->active_screen == FPS_MENU_SCREEN_LANDING;
    Vec4 color = landing && rhi_texture_handle_is_valid(context->landing_bg_texture) ? FPS_MENU_COLOR_TEXT_HOVER : palette->background;
    EngineResult status = fps_ui_menu_draw_panel(tree, screen, color, landing ? context->landing_bg_texture : context->white_texture);
    if (status != ENGINE_RESULT_OK || !landing) { return status; }
    color = palette->background;
    color.w = FPS_FRONTEND_DIM_ALPHA;
    status = fps_ui_menu_draw_panel(tree, screen, color, context->white_texture);
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_FRONTEND_GRADIENT_STEPS; index += U32_ONE) {
        color.w = FPS_FRONTEND_GRADIENT_ALPHA * (FPS_FRONTEND_FULL - (float)index / (float)FPS_FRONTEND_GRADIENT_STEPS);
        UiRect strip = {screen.width * FPS_FRONTEND_GRADIENT_WIDTH * (float)index, FLOAT_ZERO,
            screen.width * FPS_FRONTEND_GRADIENT_WIDTH, screen.height};
        status = fps_ui_menu_draw_panel(tree, strip, color, context->white_texture);
    }
    return status;
}

static EngineResult buttons(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context, const FpsUiPalette *palette)
{
    for (uint32_t index = U32_ZERO; index < menu->item_count; index += U32_ONE) {
        const FpsUiMenuItem *item = &menu->items[index];
        bool selected = menu->selected_index == (int32_t)index || menu->hovered_index == (int32_t)index;
        bool primary = index == U32_ZERO;
        UiRect rect = item->rect;
        EngineResult status = fps_ui_menu_draw_panel(tree, rect, selected ? palette->text : palette->border, context->white_texture);
        rect.x += FPS_FRONTEND_BORDER;
        rect.y += FPS_FRONTEND_BORDER;
        rect.width -= FPS_FRONTEND_BORDER * FPS_MENU_F32_TWO;
        rect.height -= FPS_FRONTEND_BORDER * FPS_MENU_F32_TWO;
        if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_panel(tree, rect, primary ? palette->accent : (selected ? palette->raised : palette->surface), context->white_texture); }
        UiRect marker = {rect.x, rect.y, rect.width * FPS_FRONTEND_MARKER_WIDTH, rect.height};
        if (status == ENGINE_RESULT_OK && selected) { status = fps_ui_menu_draw_panel(tree, marker, palette->teal, context->white_texture); }
        UiRect label_rect = {rect.x + rect.width * FPS_FRONTEND_TEXT_INSET, rect.y + rect.height * FPS_FRONTEND_TEXT_Y,
            rect.width * FPS_FRONTEND_TEXT_WIDTH, rect.height * FPS_FRONTEND_LABEL_HEIGHT};
        if (menu->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS && item->action != FPS_MENU_ACTION_BACK) {
            char number[FPS_MENU_LABEL_CAP] = CORE_ZERO_INIT;
            snprintf(number, sizeof(number), FPS_FRONTEND_FMT_INDEX, index + U32_ONE);
            UiRect number_rect = {label_rect.x, rect.y + rect.height * FPS_FRONTEND_TEXT_Y, label_rect.width, rect.height * FPS_FRONTEND_HALF};
            if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = number_rect,
                .text = string_view_from_cstr(number), .color = palette->teal, .target_size = FPS_FRONTEND_TITLE_SIZE}); }
            label_rect.y = rect.y + rect.height * FPS_FRONTEND_SLOT_TEXT_Y;
            label_rect.height = rect.height * FPS_FRONTEND_SLOT_TEXT_HEIGHT;
        }
        if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = label_rect,
            .text = string_view_from_cstr(item->label), .color = palette->text, .target_size = FPS_FRONTEND_TEXT_SIZE}); }
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_frontend_build(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context)
{
    if (menu == NULL || tree == NULL || context == NULL || menu->item_count > FPS_MENU_MAX_ITEMS) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsUiPalette fallback = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    const FpsUiPalette *palette = context->theme != NULL ? &context->theme->palette : &fallback;
    EngineResult status = background(menu, tree, context, palette);
    float width = menu->canvas_width;
    float height = menu->canvas_height;
    UiRect badge = {width * FPS_FRONTEND_MARGIN, height * FPS_FRONTEND_BADGE_Y, width * FPS_FRONTEND_TEXT_WIDTH, height * FPS_FRONTEND_LINE_HEIGHT};
    if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = badge,
        .text = text(context, FPS_FRONTEND_EYEBROW), .color = palette->teal, .target_size = FPS_FRONTEND_CAPTION_SIZE}); }
    const char *title_key = FPS_FRONTEND_HERO;
    if (menu->active_screen == FPS_MENU_SCREEN_PAUSE) { title_key = FPS_FRONTEND_PAUSE_TITLE; }
    if (menu->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS) { title_key = FPS_FRONTEND_SLOTS_TITLE; }
    if (menu->active_screen == FPS_MENU_SCREEN_GAME_OVER) { title_key = FPS_FRONTEND_GAMEOVER_TITLE; }
    if (menu->active_screen == FPS_MENU_SCREEN_VICTORY) { title_key = FPS_FRONTEND_VICTORY_TITLE; }
    UiRect hero = {width * FPS_FRONTEND_MARGIN, height * FPS_FRONTEND_TITLE_Y, width * FPS_FRONTEND_CONTENT_WIDTH, height * FPS_FRONTEND_TITLE_HEIGHT};
    if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = hero,
        .text = text(context, title_key), .color = palette->text, .target_size = FPS_FRONTEND_TITLE_SIZE}); }
    if (menu->active_screen == FPS_MENU_SCREEN_LANDING) {
        UiRect subtitle = {hero.x, hero.y + hero.height, hero.width, height * FPS_FRONTEND_LINE_HEIGHT};
        if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = subtitle,
            .text = text(context, FPS_FRONTEND_SUBTITLE), .color = palette->muted, .target_size = FPS_FRONTEND_CAPTION_SIZE}); }
        UiRect brief = {width * FPS_FRONTEND_BRIEF_X, height * FPS_FRONTEND_BRIEF_Y, width * FPS_FRONTEND_BRIEF_WIDTH, height * FPS_FRONTEND_BRIEF_HEIGHT};
        if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_panel(tree, brief, palette->surface, context->white_texture); }
        UiRect heading = {brief.x + width * FPS_FRONTEND_BRIEF_PAD, brief.y + brief.height * FPS_FRONTEND_BRIEF_LABEL_Y,
            brief.width - width * FPS_FRONTEND_BRIEF_PAD * FPS_MENU_F32_TWO, brief.height * FPS_FRONTEND_BRIEF_BODY_Y};
        if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = heading,
            .text = text(context, FPS_FRONTEND_BRIEFING), .color = palette->teal, .target_size = FPS_FRONTEND_TEXT_SIZE}); }
        heading.y += brief.height * FPS_FRONTEND_BRIEF_BODY_Y;
        heading.height = brief.height * FPS_FRONTEND_BRIEF_BODY_HEIGHT;
        if (status == ENGINE_RESULT_OK) { status = label(menu, tree, context, (FpsUiMenuTextDesc){.box = heading,
            .text = text(context, FPS_FRONTEND_BRIEFING_BODY), .color = palette->text, .target_size = FPS_FRONTEND_TEXT_SIZE}); }
    }
    if (status == ENGINE_RESULT_OK) { status = buttons(menu, tree, context, palette); }
    UiRect footer = {width * FPS_FRONTEND_MARGIN, height * FPS_FRONTEND_FOOTER_Y, width * FPS_FRONTEND_TEXT_WIDTH, height * FPS_FRONTEND_LINE_HEIGHT};
    return status == ENGINE_RESULT_OK ? label(menu, tree, context, (FpsUiMenuTextDesc){.box = footer,
        .text = text(context, FPS_FRONTEND_HINT), .color = palette->muted, .target_size = FPS_FRONTEND_CAPTION_SIZE}) : status;
}
