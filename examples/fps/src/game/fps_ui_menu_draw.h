#ifndef GAME_FPS_UI_MENU_DRAW_H
#define GAME_FPS_UI_MENU_DRAW_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_menu.h"
#include "ui/ui_widget_tree.h"

ENGINE_NODISCARD EngineResult fps_ui_menu_draw_build_widgets(
    const FpsUiMenu *menu,
    UiWidgetTree *tree,
    const FpsUiMenuDrawContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_menu_draw_panel(UiWidgetTree *tree, UiRect box, Vec4 color, RhiTextureHandle texture);
typedef struct FpsUiMenuTextDesc {
    UiRect box;
    StringView text;
    const AssetFontAtlas *font;
    RhiTextureHandle texture;
    Vec4 color;
    UiTextAlign align;
    float target_size;
    bool shrink_to_fit;
} FpsUiMenuTextDesc;
ENGINE_NODISCARD EngineResult fps_ui_menu_draw_text(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuTextDesc *descriptor);
#endif
