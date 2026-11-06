#ifndef GAME_FPS_UI_MENU_H
#define GAME_FPS_UI_MENU_H

#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_save_slots_defs.h"
#include "game/fps_ui_menu_defs.h"
#include "game/fps_ui_settings_view.h"
#include "memory/allocator.h"
#include "renderer/rhi/rhi_types.h"
#include "ui/ui_widget_tree.h"
#include "vfs/vfs_context.h"

struct FpsHudTexts;
struct InputActionMap;
struct I18nContext;
struct FpsUiTheme;

typedef enum FpsMenuScreen {
    FPS_MENU_SCREEN_NONE,
    FPS_MENU_SCREEN_PAUSE,
    FPS_MENU_SCREEN_SETTINGS,
    FPS_MENU_SCREEN_HELP,
    FPS_MENU_SCREEN_GAME_OVER,
    FPS_MENU_SCREEN_VICTORY,
    FPS_MENU_SCREEN_LANDING,
    FPS_MENU_SCREEN_SAVE_SLOTS,
    FPS_MENU_SCREEN_SHOP,
    FPS_MENU_SCREEN_COUNT
} FpsMenuScreen;

typedef enum FpsMenuItemId {
    FPS_MENU_ITEM_RESUME,
    FPS_MENU_ITEM_SETTINGS,
    FPS_MENU_ITEM_RESTART,
    FPS_MENU_ITEM_LANGUAGE,
    FPS_MENU_ITEM_TEXT_SCALE,
    FPS_MENU_ITEM_HELP,
    FPS_MENU_ITEM_BACK,
    FPS_MENU_ITEM_CONTINUE,
    FPS_MENU_ITEM_NEW_GAME,
    FPS_MENU_ITEM_LOAD_GAME,
    FPS_MENU_ITEM_SAVE_GAME,
    FPS_MENU_ITEM_EXIT,
    FPS_MENU_ITEM_SLOT_0,
    FPS_MENU_ITEM_SLOT_1,
    FPS_MENU_ITEM_SLOT_2,
    FPS_MENU_ITEM_SHOP_BASE,
    FPS_MENU_ITEM_COUNT
} FpsMenuItemId;

typedef enum FpsMenuAction {
    FPS_MENU_ACTION_NONE,
    FPS_MENU_ACTION_RESUME,
    FPS_MENU_ACTION_OPEN_SETTINGS,
    FPS_MENU_ACTION_RESTART,
    FPS_MENU_ACTION_TOGGLE_LANGUAGE,
    FPS_MENU_ACTION_CYCLE_TEXT_SCALE,
    FPS_MENU_ACTION_OPEN_HELP,
    FPS_MENU_ACTION_BACK,
    FPS_MENU_ACTION_CONTINUE,
    FPS_MENU_ACTION_NEW_GAME,
    FPS_MENU_ACTION_OPEN_LOAD_SLOTS,
    FPS_MENU_ACTION_OPEN_SAVE_SLOTS,
    FPS_MENU_ACTION_SELECT_SLOT_0,
    FPS_MENU_ACTION_SELECT_SLOT_1,
    FPS_MENU_ACTION_SELECT_SLOT_2,
    FPS_MENU_ACTION_EXIT_GAME,
    FPS_MENU_ACTION_OPEN_SHOP,
    FPS_MENU_ACTION_SHOP_BUY_BASE,
    FPS_MENU_ACTION_COUNT
} FpsMenuAction;

typedef struct FpsMenuPreferences {
    uint32_t version;
    char locale[FPS_MENU_LOCALE_CAP];
    float text_scale;
    bool reduced_motion;
} FpsMenuPreferences;

typedef struct FpsUiMenuItem {
    FpsMenuItemId id;
    FpsMenuAction action;
    char label[FPS_MENU_LABEL_CAP];
    UiRect rect;
} FpsUiMenuItem;

typedef struct FpsUiMenu {
    const struct FpsUiTheme *theme;
    FpsMenuScreen active_screen;
    FpsMenuScreen return_screen;
    int32_t selected_index;
    int32_t hovered_index;
    bool is_mouse_pressed;
    bool is_binding_capture;
    uint32_t control_index;
    uint32_t item_count;
    FpsUiMenuItem items[FPS_MENU_MAX_ITEMS];
    UiRect card_rect;
    FpsMenuPreferences prefs;
    FpsUiSettingsView settings_view;
    const struct FpsHudTexts *texts;
    float canvas_width;
    float canvas_height;
    bool has_save;
    bool is_saving_slots;
    FpsSaveSlotMeta slot_metas[FPS_SAVE_SLOT_COUNT];
    bool is_initialized;
} FpsUiMenu;

typedef struct FpsUiMenuDrawContext {
    const struct FpsUiTheme *theme;
    RhiTextureHandle white_texture;
    RhiTextureHandle font_texture_regular;
    RhiTextureHandle font_texture_bold;
    const RhiTextureHandle *shop_images;
    RhiTextureHandle landing_bg_texture;
    const AssetFontAtlas *font_regular;
    const AssetFontAtlas *font_bold;
    const FpsRenderSnapshot *snapshot;
    const struct FpsHudTexts *texts;
    const struct InputActionMap *action_map;
    struct I18nContext *i18n;
} FpsUiMenuDrawContext;

ENGINE_NODISCARD EngineResult fps_ui_menu_prefs_default(
    FpsMenuPreferences *out_prefs);

ENGINE_NODISCARD EngineResult fps_ui_menu_prefs_load(
    FpsMenuPreferences *prefs,
    VfsContext *vfs,
    const char *uri,
    Allocator *scratch);

ENGINE_NODISCARD EngineResult fps_ui_menu_prefs_save(
    const FpsMenuPreferences *prefs,
    VfsContext *vfs,
    const char *uri);

ENGINE_NODISCARD EngineResult fps_ui_menu_init(
    FpsUiMenu *menu);

ENGINE_NODISCARD EngineResult fps_ui_menu_set_screen(
    FpsUiMenu *menu,
    FpsMenuScreen screen);

ENGINE_NODISCARD EngineResult fps_ui_menu_set_screen_localized(
    FpsUiMenu *menu,
    FpsMenuScreen screen,
    const struct FpsHudTexts *texts);

ENGINE_NODISCARD EngineResult fps_ui_menu_layout(
    FpsUiMenu *menu,
    float canvas_width,
    float canvas_height);

ENGINE_NODISCARD EngineResult fps_ui_menu_nav_up(
    FpsUiMenu *menu);

ENGINE_NODISCARD EngineResult fps_ui_menu_nav_down(
    FpsUiMenu *menu);

ENGINE_NODISCARD EngineResult fps_ui_menu_adjust_left(
    FpsUiMenu *menu);

ENGINE_NODISCARD EngineResult fps_ui_menu_adjust_right(
    FpsUiMenu *menu);

ENGINE_NODISCARD EngineResult fps_ui_menu_activate(
    FpsUiMenu *menu,
    FpsMenuAction *out_action);

ENGINE_NODISCARD EngineResult fps_ui_menu_on_mouse_move(
    FpsUiMenu *menu,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult fps_ui_menu_on_mouse_down(
    FpsUiMenu *menu,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult fps_ui_menu_on_mouse_up(
    FpsUiMenu *menu,
    float mouse_x,
    float mouse_y,
    FpsMenuAction *out_action);

ENGINE_NODISCARD EngineResult fps_ui_menu_build_widgets(
    const FpsUiMenu *menu,
    UiWidgetTree *tree,
    const FpsUiMenuDrawContext *ctx);

#endif
