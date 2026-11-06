#ifndef GAME_FPS_UI_SETTINGS_VIEW_DEFS_H
#define GAME_FPS_UI_SETTINGS_VIEW_DEFS_H

#include "math/vec4.h"

typedef enum FpsSettingsTab {
    FPS_SETTINGS_TAB_GENERAL,
    FPS_SETTINGS_TAB_GRAPHICS,
    FPS_SETTINGS_TAB_AUDIO,
    FPS_SETTINGS_TAB_CONTROLS,
    FPS_SETTINGS_TAB_COUNT
} FpsSettingsTab;

#define FPS_SETTINGS_VIEW_MAX_ROWS 12U
#define FPS_SETTINGS_VIEW_PAGE_SIZE 8U

#define FPS_SETTINGS_CARD_W 1440.0f
#define FPS_SETTINGS_CARD_H 800.0f
#define FPS_SETTINGS_LAYOUT_HALF (0.5F)
#define FPS_SETTINGS_LAYOUT_TWO (2.0F)
#define FPS_SETTINGS_TABS_GAP (16.0F)
#define FPS_SETTINGS_TAB_H 38.0f
#define FPS_SETTINGS_ROW_H 44.0f
#define FPS_SETTINGS_ROW_GAP 6.0f
#define FPS_SETTINGS_CARD_PAD 20.0f
#define FPS_SETTINGS_BOTTOM_BTN_W 240.0f
#define FPS_SETTINGS_BOTTOM_BTN_H 36.0f
#define FPS_SETTINGS_LABEL_COL_W 300.0f
#define FPS_SETTINGS_VAL_COL_W 360.0f

#define FPS_SETTINGS_COLOR_TAB_NORMAL ((Vec4){ 0.10f, 0.14f, 0.20f, 0.85f })
#define FPS_SETTINGS_COLOR_TAB_ACTIVE ((Vec4){ 0.20f, 0.45f, 0.75f, 0.95f })
#define FPS_SETTINGS_COLOR_ROW_NORMAL ((Vec4){ 0.08f, 0.11f, 0.16f, 0.60f })
#define FPS_SETTINGS_COLOR_ROW_SELECTED ((Vec4){ 0.15f, 0.25f, 0.40f, 0.90f })
#define FPS_SETTINGS_COLOR_APPLY_BTN ((Vec4){ 0.18f, 0.55f, 0.25f, 0.95f })
#define FPS_SETTINGS_COLOR_BACK_BTN ((Vec4){ 0.35f, 0.15f, 0.15f, 0.95f })
#define FPS_SETTINGS_COLOR_TEXT ((Vec4){ 0.85f, 0.88f, 0.92f, 1.0f })
#define FPS_SETTINGS_COLOR_ACCENT ((Vec4){ 0.35f, 0.75f, 0.95f, 1.0f })
#define FPS_SETTINGS_COLOR_REBIND ((Vec4){ 0.95f, 0.80f, 0.20f, 1.0f })

#define FPS_SETTINGS_FOV_STEP 5.0f

#define FPS_SETTINGS_RES_COUNT 4U
#define FPS_SETTINGS_RES_W_0 1280U
#define FPS_SETTINGS_RES_H_0 720U
#define FPS_SETTINGS_RES_W_1 1600U
#define FPS_SETTINGS_RES_H_1 900U
#define FPS_SETTINGS_RES_W_2 1920U
#define FPS_SETTINGS_RES_H_2 1080U
#define FPS_SETTINGS_RES_W_3 2560U
#define FPS_SETTINGS_RES_H_3 1440U

#define FPS_SETTINGS_LOCALE_KEY_APPLY "fps.ui.menu_apply"
#define FPS_SETTINGS_LOCALE_KEY_BACK "fps.ui.menu_back"
#define FPS_SETTINGS_LOCALE_KEY_WAITING "fps.ui.controls_waiting"
#define FPS_SETTINGS_LOCALE_KEY_TAB_GENERAL "fps.ui.menu_tab_general"
#define FPS_SETTINGS_LOCALE_KEY_TAB_GRAPHICS "fps.ui.menu_tab_graphics"
#define FPS_SETTINGS_LOCALE_KEY_TAB_AUDIO "fps.ui.menu_tab_audio"
#define FPS_SETTINGS_LOCALE_KEY_TAB_CONTROLS "fps.ui.menu_tab_controls"
#define FPS_SETTINGS_TEXT_ON "ON"
#define FPS_SETTINGS_TEXT_OFF "OFF"
#define FPS_SETTINGS_VALUE_CAPACITY 64U
#define FPS_SETTINGS_ROW_TEXT_INSET (12.0F)
#define FPS_SETTINGS_ROW_FONT_SIZE (18.0F)
#define FPS_SETTINGS_BUTTON_FONT_SIZE (16.0F)
#define FPS_SETTINGS_PERCENT_MULTIPLIER (100.0F)
#define FPS_SETTINGS_FMT_STRING "%s"
#define FPS_SETTINGS_FMT_SCALE "%.2fx"

#define FPS_SETTINGS_FMT_PERCENT "%.0f%%"
#define FPS_SETTINGS_FMT_FOV "%.0f\xc2\xb0"
#define FPS_SETTINGS_FMT_RES "%u x %u"
#define FPS_SETTINGS_FMT_PAGE "PAGE %u / %u"

#define FPS_SETTINGS_SCREEN_SPAN (0.88F)
#define FPS_SETTINGS_SCREEN_HEIGHT (0.86F)
#define FPS_SETTINGS_TITLE_SPACE (0.10F)
#define FPS_SETTINGS_COLUMN_LABEL (0.54F)
#define FPS_SETTINGS_COLUMN_VALUE_X (0.60F)
#define FPS_SETTINGS_COLUMN_VALUE_WIDTH (0.35F)
#define FPS_SETTINGS_KEY_TITLE "fps.ui.menu_settings"
#define FPS_SETTINGS_KEY_UNSAVED "fps.frontend.unsaved"
#define FPS_SETTINGS_KEY_SAVED "fps.frontend.saved"
#define FPS_SETTINGS_KEY_CONTROL_HINT "fps.frontend.controls_hint"
#define FPS_SETTINGS_KEY_ON "fps.frontend.on"
#define FPS_SETTINGS_KEY_OFF "fps.frontend.off"
#define FPS_SETTINGS_KEY_WINDOWED "fps.frontend.windowed"
#define FPS_SETTINGS_KEY_BORDERLESS "fps.frontend.borderless"
#define FPS_SETTINGS_KEY_FULLSCREEN "fps.frontend.fullscreen"
#define FPS_SETTINGS_ROW_KEYS {{"fps.frontend.language", "fps.frontend.text_scale", "fps.frontend.show_fps", "fps.frontend.show_fps"}, {"fps.frontend.resolution", "fps.frontend.display_mode", "fps.frontend.vsync", "fps.frontend.fov"}, {"fps.frontend.master_volume", "fps.frontend.music_volume", "fps.frontend.sfx_volume", "fps.frontend.ui_volume"}}
#define FPS_SETTINGS_ROW_KEY_COUNT 4U
#define FPS_SETTINGS_ROW_TAB_COUNT 3U
#define FPS_SETTINGS_HEADER_FONT_SIZE (28.0F)
#define FPS_SETTINGS_STATUS_FONT_SIZE (12.0F)
#define FPS_SETTINGS_MIN_LAYOUT_SCALE (0.65F)
#define FPS_SETTINGS_SLIDER_SPAN (0.60F)
#define FPS_SETTINGS_SLIDER_HEIGHT (3.0F)
#define FPS_SETTINGS_SLIDER_TEXT_WIDTH (0.35F)
#define FPS_SETTINGS_FOV_ROW 3U
#define FPS_SETTINGS_FMT_PAGE_COUNT "%u / %u"
#endif
