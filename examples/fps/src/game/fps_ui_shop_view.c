#include "game/fps_ui_shop_view.h"
#include <stdio.h>
#include "core/core_defs.h"
#include "game/fps_shop.h"
#include "game/fps_ui_menu_draw.h"
#include "game/fps_ui_shop_view_defs.h"
#include "game/fps_ui_theme.h"

static uint32_t column_count(const FpsUiMenu *menu)
{
    return menu->canvas_width >= menu->canvas_height * FPS_SHOP_VIEW_WIDE_ASPECT ? FPS_SHOP_VIEW_WIDE_COLUMNS : FPS_SHOP_VIEW_NARROW_COLUMNS;
}

static UiRect group_rect(const FpsUiMenu *menu, uint32_t group)
{
    uint32_t columns = column_count(menu);
    float gap = menu->canvas_width * FPS_SHOP_VIEW_GAP;
    float width = (menu->card_rect.width - (float)(columns - U32_ONE) * gap) / (float)columns;
    uint32_t row_count = (FPS_SHOP_CAT_COUNT + columns - U32_ONE) / columns;
    float block = menu->card_rect.height * FPS_SHOP_VIEW_CONTENT / (float)row_count;
    return (UiRect){menu->card_rect.x + (float)(group % columns) * (width + gap),
        menu->card_rect.y + menu->card_rect.height * FPS_SHOP_VIEW_HEADER + (float)(group / columns) * block,
        width, block};
}

EngineResult fps_ui_shop_view_layout(FpsUiMenu *menu, float width, float height)
{
    if (menu == NULL || width <= FLOAT_ZERO || height <= FLOAT_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    menu->canvas_width = width;
    menu->canvas_height = height;
    menu->card_rect = (UiRect){width * FPS_SHOP_VIEW_MARGIN, height * FPS_SHOP_VIEW_MARGIN,
        width * FPS_SHOP_VIEW_SPAN, height * FPS_SHOP_VIEW_SPAN};
    uint32_t rows[FPS_SHOP_CAT_COUNT] = CORE_ZERO_INIT;
    for (uint32_t index = U32_ZERO; index < menu->item_count; index += U32_ONE) {
        FpsUiMenuItem *item = &menu->items[index];
        if (item->action == FPS_MENU_ACTION_BACK) {
            item->rect = (UiRect){menu->card_rect.x, menu->card_rect.y + menu->card_rect.height * (FPS_MENU_F32_ONE - FPS_SHOP_VIEW_FOOTER),
                menu->card_rect.width * FPS_SHOP_VIEW_CLOSE_WIDTH, menu->card_rect.height * FPS_SHOP_VIEW_FOOTER};
            continue;
        }
        uint32_t id = (uint32_t)(item->action - FPS_MENU_ACTION_SHOP_BUY_BASE);
        const FpsShopEntry *entry = fps_shop_get_entry((FpsShopItemId)id);
        if (entry == NULL || entry->category >= FPS_SHOP_CAT_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        UiRect group = group_rect(menu, (uint32_t)entry->category);
        float header = menu->card_rect.height * FPS_SHOP_VIEW_GROUP_HEADER;
        float step = (group.height - header) / (float)FPS_SHOP_VIEW_ROWS;
        float gap = menu->canvas_height * FPS_SHOP_VIEW_GAP;
        item->rect = (UiRect){group.x, group.y + header + (float)rows[entry->category] * step, group.width, step - gap};
        rows[entry->category] += U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_shop_view_navigate(FpsUiMenu *menu, bool right)
{
    if (menu == NULL || menu->selected_index < I32_ZERO || (uint32_t)menu->selected_index >= menu->item_count) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    UiRect selected = menu->items[menu->selected_index].rect;
    int32_t best = menu->selected_index;
    float best_score = menu->canvas_width * menu->canvas_width + menu->canvas_height * menu->canvas_height;
    for (uint32_t index = U32_ZERO; index < menu->item_count; index += U32_ONE) {
        if (menu->items[index].action == FPS_MENU_ACTION_BACK) { continue; }
        UiRect candidate = menu->items[index].rect;
        float horizontal = candidate.x - selected.x;
        if ((right && horizontal <= FLOAT_ZERO) || (!right && horizontal >= FLOAT_ZERO)) { continue; }
        float vertical = candidate.y - selected.y;
        float score = horizontal * horizontal + vertical * vertical;
        if (score < best_score) { best_score = score; best = (int32_t)index; }
    }
    menu->selected_index = best;
    menu->hovered_index = FPS_MENU_INDEX_NONE;
    return ENGINE_RESULT_OK;
}

static StringView localized(const FpsUiMenuDrawContext *context, const char *key)
{
    StringView text = string_view_from_cstr(key);
    if (context->i18n != NULL) { engine_result_ignore(i18n_get_text_by_key(context->i18n, string_view_from_cstr(key), &text)); }
    return text;
}

static StringView item_name(const FpsUiMenuDrawContext *context, uint32_t id, const FpsShopEntry *entry)
{
    static const char *const keys[] = FPS_SHOP_VIEW_ITEM_KEYS;
    StringView name = string_view_from_cstr(entry->name);
    if (context->i18n != NULL && id < FPS_SHOP_ITEM_COUNT) {
        engine_result_ignore(i18n_get_text_by_key(context->i18n, string_view_from_cstr(keys[id]), &name));
    }
    return name;
}

static EngineResult draw_card(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context, uint32_t index)
{
    FpsUiPalette fallback = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    const FpsUiPalette *palette = context->theme != NULL ? &context->theme->palette : &fallback;
    const FpsUiMenuItem *item = &menu->items[index];
    bool selected = menu->selected_index == (int32_t)index || menu->hovered_index == (int32_t)index;
    UiRect rect = item->rect;
    Vec4 border = selected ? palette->teal : palette->border;
    EngineResult status = fps_ui_menu_draw_panel(tree, rect, border, context->white_texture);
    rect.x += FPS_SHOP_VIEW_BORDER;
    rect.y += FPS_SHOP_VIEW_BORDER;
    rect.width -= FPS_SHOP_VIEW_BORDER * FPS_MENU_F32_TWO;
    rect.height -= FPS_SHOP_VIEW_BORDER * FPS_MENU_F32_TWO;
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_panel(tree, rect, selected ? palette->raised : palette->surface, context->white_texture); }
    if (item->action == FPS_MENU_ACTION_BACK) {
        rect.y += rect.height * FPS_SHOP_VIEW_FOOTER_INSET;
        rect.height *= FPS_SHOP_VIEW_HALF;
        return status == ENGINE_RESULT_OK ? fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = rect, .text = localized(context, FPS_SETTINGS_LOCALE_KEY_BACK), .font = context->font_regular, .texture = context->font_texture_regular, .color = FPS_SHOP_VIEW_WHITE, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_SHOP_VIEW_TEXT_SIZE}) : status;
    }
    uint32_t id = (uint32_t)(item->action - FPS_MENU_ACTION_SHOP_BUY_BASE);
    const FpsShopEntry *entry = fps_shop_get_entry((FpsShopItemId)id);
    if (entry == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (context->shop_images != NULL && rhi_texture_handle_is_valid(context->shop_images[id]) && status == ENGINE_RESULT_OK) {
        float image_height = rect.height * FPS_SHOP_VIEW_IMAGE_HEIGHT;
        float image_width = image_height * FPS_SHOP_VIEW_IMAGE_ASPECT;
        if (image_width > rect.width) { image_width = rect.width; image_height = image_width / FPS_SHOP_VIEW_IMAGE_ASPECT; }
        UiRect image = {rect.x + (rect.width - image_width) * FPS_SHOP_VIEW_HALF, rect.y, image_width, image_height};
        status = fps_ui_menu_draw_panel(tree, image, FPS_SHOP_VIEW_WHITE, context->shop_images[id]);
    }
    UiRect name = {rect.x + rect.width * FPS_SHOP_VIEW_MARGIN, rect.y + rect.height * FPS_SHOP_VIEW_LABEL_Y,
        rect.width * FPS_SHOP_VIEW_NAME_WIDTH, rect.height * FPS_SHOP_VIEW_LABEL_HEIGHT};
    bool affordable = context->snapshot == NULL || context->snapshot->player.cash >= entry->price;
    Vec4 color = affordable ? FPS_SHOP_VIEW_WHITE : palette->muted;
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = name, .text = item_name(context, id, entry), .font = context->font_regular, .texture = context->font_texture_regular, .color = color, .align = UI_TEXT_ALIGN_LEFT, .target_size = FPS_SHOP_VIEW_TEXT_SIZE}); }
    char price[FPS_MENU_LABEL_CAP] = CORE_ZERO_INIT;
    snprintf(price, sizeof(price), FPS_SHOP_VIEW_FMT_PRICE, entry->price);
    name.x = rect.x + rect.width * FPS_SHOP_VIEW_NAME_WIDTH;
    name.width = rect.width * FPS_SHOP_VIEW_PRICE_WIDTH;
    return status == ENGINE_RESULT_OK ? fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = name, .text = string_view_from_cstr(price), .font = context->font_regular, .texture = context->font_texture_regular, .color = affordable ? palette->teal : palette->muted, .align = UI_TEXT_ALIGN_RIGHT, .target_size = FPS_SHOP_VIEW_TEXT_SIZE, .shrink_to_fit = true}) : status;
}

static EngineResult detail(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context, const FpsUiPalette *palette)
{
    if (menu->selected_index < I32_ZERO || (uint32_t)menu->selected_index >= menu->item_count ||
        menu->items[menu->selected_index].action == FPS_MENU_ACTION_BACK) { return ENGINE_RESULT_OK; }
    uint32_t id = (uint32_t)(menu->items[menu->selected_index].action - FPS_MENU_ACTION_SHOP_BUY_BASE);
    const FpsShopEntry *entry = fps_shop_get_entry((FpsShopItemId)id);
    if (entry == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    UiRect rect = group_rect(menu, FPS_SHOP_CAT_MEDKIT);
    float header = menu->card_rect.height * FPS_SHOP_VIEW_GROUP_HEADER;
    float step = (rect.height - header) / (float)FPS_SHOP_VIEW_ROWS;
    rect.y += header + step * FPS_SHOP_VIEW_DETAIL_Y;
    rect.height = step * FPS_SHOP_VIEW_DETAIL_HEIGHT;
    EngineResult status = fps_ui_menu_draw_panel(tree, rect, palette->raised, context->white_texture);
    UiRect label = {rect.x, rect.y, rect.width, rect.height * FPS_SHOP_VIEW_DETAIL_LABEL_HEIGHT};
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = label,
        .text = localized(context, FPS_SHOP_VIEW_DETAIL_KEY), .font = context->font_regular, .texture = context->font_texture_regular,
        .color = palette->muted, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_SHOP_VIEW_TEXT_SIZE, .shrink_to_fit = true}); }
    if (status == ENGINE_RESULT_OK && context->shop_images != NULL && rhi_texture_handle_is_valid(context->shop_images[id])) {
        UiRect art = {rect.x, rect.y + rect.height * FPS_SHOP_VIEW_DETAIL_ART_Y, rect.width, rect.height * FPS_SHOP_VIEW_DETAIL_ART_HEIGHT};
        status = fps_ui_menu_draw_panel(tree, art, FPS_SHOP_VIEW_WHITE, context->shop_images[id]);
    }
    label.y = rect.y + rect.height * FPS_SHOP_VIEW_DETAIL_NAME_Y;
    return status == ENGINE_RESULT_OK ? fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = label,
        .text = item_name(context, id, entry), .font = context->font_regular, .texture = context->font_texture_regular,
        .color = palette->text, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_SHOP_VIEW_TEXT_SIZE, .shrink_to_fit = true}) : status;
}

EngineResult fps_ui_shop_view_build(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context)
{
    if (menu == NULL || tree == NULL || context == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsUiPalette fallback = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    const FpsUiPalette *palette = context->theme != NULL ? &context->theme->palette : &fallback;
    EngineResult status = fps_ui_menu_draw_panel(tree, (UiRect){FLOAT_ZERO, FLOAT_ZERO, menu->canvas_width, menu->canvas_height}, palette->background, context->white_texture);
    UiRect title = {menu->card_rect.x, menu->card_rect.y, menu->card_rect.width, menu->card_rect.height * FPS_SHOP_VIEW_GROUP_HEADER};
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = title, .text = localized(context, FPS_SHOP_VIEW_KEY_TITLE), .font = context->font_bold != NULL ? context->font_bold : context->font_regular, .texture = context->font_texture_bold, .color = FPS_SHOP_VIEW_WHITE, .align = UI_TEXT_ALIGN_LEFT, .target_size = FPS_SHOP_VIEW_TITLE_SIZE}); }
    char funds[FPS_MENU_LABEL_CAP] = CORE_ZERO_INIT;
    snprintf(funds, sizeof(funds), FPS_SHOP_VIEW_FMT_PRICE, context->snapshot != NULL ? context->snapshot->player.cash : U32_ZERO);
    title.x += title.width * (FPS_MENU_F32_ONE - FPS_SHOP_VIEW_CLOSE_WIDTH);
    title.width *= FPS_SHOP_VIEW_CLOSE_WIDTH;
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = title, .text = string_view_from_cstr(funds), .font = context->font_regular, .texture = context->font_texture_regular, .color = palette->teal, .align = UI_TEXT_ALIGN_RIGHT, .target_size = FPS_SHOP_VIEW_TEXT_SIZE}); }
    static const char *const groups[] = {FPS_SHOP_VIEW_KEY_WEAPONS, FPS_SHOP_VIEW_KEY_AMMO, FPS_SHOP_VIEW_KEY_ARMOR, FPS_SHOP_VIEW_KEY_MEDICAL, FPS_SHOP_VIEW_KEY_THROWABLES};
    for (uint32_t group = U32_ZERO; status == ENGINE_RESULT_OK && group < FPS_SHOP_CAT_COUNT; group += U32_ONE) {
        UiRect header = group_rect(menu, group);
        header.height = menu->card_rect.height * FPS_SHOP_VIEW_GROUP_HEADER;
        status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = header, .text = localized(context, groups[group]), .font = context->font_regular, .texture = context->font_texture_regular, .color = palette->muted, .align = UI_TEXT_ALIGN_LEFT, .target_size = FPS_SHOP_VIEW_TEXT_SIZE});
    }
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < menu->item_count; index += U32_ONE) {
        status = draw_card(menu, tree, context, index);
    }
    if (status == ENGINE_RESULT_OK) { status = detail(menu, tree, context, palette); }
    UiRect hint = {menu->card_rect.x + menu->card_rect.width * FPS_SHOP_VIEW_CLOSE_WIDTH,
        menu->card_rect.y + menu->card_rect.height * (FPS_MENU_F32_ONE - FPS_SHOP_VIEW_FOOTER),
        menu->card_rect.width * (FPS_MENU_F32_ONE - FPS_SHOP_VIEW_CLOSE_WIDTH), menu->card_rect.height * FPS_SHOP_VIEW_FOOTER};
    if (status == ENGINE_RESULT_OK) { status = fps_ui_menu_draw_text(menu, tree, &(FpsUiMenuTextDesc){.box = hint,
        .text = localized(context, FPS_SHOP_VIEW_HINT_KEY), .font = context->font_regular, .texture = context->font_texture_regular,
        .color = palette->muted, .align = UI_TEXT_ALIGN_RIGHT, .target_size = FPS_SHOP_VIEW_TEXT_SIZE, .shrink_to_fit = true}); }
    return status;
}
