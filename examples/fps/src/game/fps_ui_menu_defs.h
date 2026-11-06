#ifndef GAME_FPS_UI_MENU_DEFS_H
#define GAME_FPS_UI_MENU_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "math/vec4.h"

#define FPS_MENU_PREFS_URI "@user://ui_preferences.cfg"
#define FPS_MENU_PREFS_VERSION 1U
#define FPS_MENU_LOCALE_CAP 16U
#define FPS_MENU_LABEL_CAP 64U
#define FPS_MENU_MAX_ITEMS 8U
#define FPS_MENU_PREFS_BUF_CAP 256U

#define FPS_MENU_DEFAULT_LOCALE "en-US"
#define FPS_MENU_LOCALE_TR "tr-TR"
#define FPS_MENU_LOCALE_EN "en-US"

#define FPS_MENU_DEFAULT_SCALE 1.0f
#define FPS_MENU_SCALE_STEP 0.25f
#define FPS_MENU_SCALE_MIN 1.0f
#define FPS_MENU_SCALE_MID 1.25f
#define FPS_MENU_SCALE_MAX 1.5f

#define FPS_MENU_KEY_VERSION "ui_preferences.version"
#define FPS_MENU_KEY_LOCALE "ui_preferences.locale"
#define FPS_MENU_KEY_SCALE "ui_preferences.text_scale"
#define FPS_MENU_KEY_MOTION "ui_preferences.reduced_motion"

#define FPS_MENU_PREFS_FMT "[ui_preferences]\nversion = %lld\nlocale = \"%s\"\ntext_scale = %.3f\nreduced_motion = %s\n"
#define FPS_MENU_STR_TRUE "true"
#define FPS_MENU_STR_FALSE "false"
#define FPS_MENU_FMT_STR "%s"
#define FPS_MENU_CHAR_NULL '\0'

#define FPS_MENU_TEXT_PAUSE "PAUSED"
#define FPS_MENU_TEXT_RESUME "RESUME"
#define FPS_MENU_TEXT_RESTART "RESTART"
#define FPS_MENU_TEXT_HELP "CONTROLS"
#define FPS_MENU_TEXT_BACK "BACK"
#define FPS_MENU_TEXT_LANG_EN "LANGUAGE: EN"
#define FPS_MENU_TEXT_LANG_TR "LANGUAGE: TR"
#define FPS_MENU_TEXT_SCALE_100 "TEXT SCALE: 1.0x"
#define FPS_MENU_TEXT_SCALE_125 "TEXT SCALE: 1.25x"
#define FPS_MENU_TEXT_SCALE_150 "TEXT SCALE: 1.5x"
#define FPS_MENU_TEXT_GAMEOVER "GAME OVER"
#define FPS_MENU_TEXT_VICTORY "MISSION COMPLETE"
#define FPS_MENU_FMT_KILLS "KILLS: %u"
#define FPS_MENU_FMT_SCORE "SCORE: %u"
#define FPS_MENU_FMT_STATS "KILLS: %u  |  SCORE: %u"

#define FPS_MENU_CTRL_TITLE "CONTROLS"
#define FPS_MENU_CTRL_ROW_COUNT 18U
#define FPS_MENU_CTRL_ROWS_PER_COLUMN 9U
#define FPS_MENU_CTRL_COLUMN_COUNT 2U
#define FPS_MENU_CTRL_PAGE_SIZE 8U
#define FPS_MENU_CTRL_EDIT_KEY_W 180.0f
#define FPS_MENU_CTRL_EDIT_ROW_H 29.0f
#define FPS_MENU_CTRL_EDIT_TABLE_Y 70.0f
#define FPS_MENU_CTRL_WAITING "PRESS A KEY OR MOUSE BUTTON"
#define FPS_MENU_CTRL_HINT "UP/DOWN: SELECT  ENTER: CHANGE  BACKSPACE: RESET  ESC: BACK"
#define FPS_MENU_CTRL_WAITING_KEY "fps.ui.controls_waiting"
#define FPS_MENU_CTRL_HINT_KEY "fps.ui.controls_rebind_hint"

#define FPS_MENU_CTRL_KEY_MOVE "WASD"
#define FPS_MENU_CTRL_ACT_MOVE "MOVE"
#define FPS_MENU_CTRL_KEY_LOOK "MOUSE / ARROWS"
#define FPS_MENU_CTRL_KEY_SPRINT "SHIFT"
#define FPS_MENU_CTRL_KEY_JUMP "SPACE"
#define FPS_MENU_CTRL_KEY_FIRE "LMB"
#define FPS_MENU_CTRL_KEY_RELOAD "R"
#define FPS_MENU_CTRL_KEY_INTERACT "E"
#define FPS_MENU_CTRL_KEY_CROUCH "C"
#define FPS_MENU_CTRL_KEY_PRONE "Z"
#define FPS_MENU_CTRL_KEY_WEAPONS "1-5"
#define FPS_MENU_CTRL_KEY_GRENADE "G"
#define FPS_MENU_CTRL_KEY_FLASH "H"
#define FPS_MENU_CTRL_KEY_TRICK "F"
#define FPS_MENU_CTRL_KEY_PAUSE "ESC"
#define FPS_MENU_CTRL_KEY_LANG "F10"
#define FPS_MENU_CTRL_KEY_RESTART "R"
#define FPS_MENU_CTRL_KEY_NAV "UP / DOWN"
#define FPS_MENU_CTRL_KEY_SELECT "ENTER / LMB"

#define FPS_MENU_ACT_NAME_MOVE "move"
#define FPS_MENU_ACT_NAME_NONE ""
#define FPS_MENU_ACT_NAME_SPRINT "fps_sprint"
#define FPS_MENU_ACT_NAME_JUMP "jump"
#define FPS_MENU_ACT_NAME_FIRE "fire"
#define FPS_MENU_ACT_NAME_RELOAD "reload"
#define FPS_MENU_ACT_NAME_INTERACT "interact"
#define FPS_MENU_ACT_NAME_CROUCH "fps_crouch"
#define FPS_MENU_ACT_NAME_PRONE "fps_prone"
#define FPS_MENU_ACT_NAME_GRENADE "fps_throw_grenade"
#define FPS_MENU_ACT_NAME_FLASH "fps_throw_flash"
#define FPS_MENU_ACT_NAME_TRICK "fps_weapon_trick"
#define FPS_MENU_ACT_NAME_PAUSE "pause"
#define FPS_MENU_ACT_NAME_LANG "fps_locale"
#define FPS_MENU_ACT_NAME_RESTART "fps_restart"

#define FPS_MENU_CARD_W 420.0f
#define FPS_MENU_HELP_CARD_W 720.0f
#define FPS_MENU_CARD_H 340.0f
#define FPS_MENU_BTN_W 340.0f
#define FPS_MENU_BTN_H 36.0f
#define FPS_MENU_BTN_GAP 10.0f
#define FPS_MENU_TITLE_Y 16.0f
#define FPS_MENU_TITLE_H 30.0f
#define FPS_MENU_SUBTITLE_Y 52.0f
#define FPS_MENU_SUBTITLE_H 24.0f
#define FPS_MENU_FIRST_BTN_Y 64.0f
#define FPS_MENU_END_FIRST_BTN_Y 110.0f
#define FPS_MENU_CARD_PAD 20.0f
#define FPS_MENU_CTRL_COL_KEY_W 104.0f
#define FPS_MENU_CTRL_COL_GAP 8.0f
#define FPS_MENU_CTRL_COLUMN_GAP 20.0f
#define FPS_MENU_CTRL_ROW_H 25.0f
#define FPS_MENU_CTRL_ROW_BOX_H 21.0f
#define FPS_MENU_CTRL_TABLE_Y 52.0f
#define FPS_MENU_BASE_FONT_SIZE 24.0f
#define FPS_MENU_TITLE_FONT_SIZE 20.0f
#define FPS_MENU_BODY_FONT_SIZE 15.0f
#define FPS_MENU_BTN_TEXT_PAD_X 12.0f
#define FPS_MENU_BTN_TEXT_PAD_Y 6.0f

#define FPS_MENU_COLOR_BACKDROP ((Vec4){ 0.0f, 0.0f, 0.0f, 0.65f })
#define FPS_MENU_COLOR_CARD_BG ((Vec4){ 0.05f, 0.07f, 0.10f, 0.92f })
#define FPS_MENU_COLOR_CARD_BORDER ((Vec4){ 0.22f, 0.30f, 0.42f, 0.85f })
#define FPS_MENU_COLOR_BTN_NORMAL ((Vec4){ 0.10f, 0.14f, 0.20f, 0.85f })
#define FPS_MENU_COLOR_BTN_HOVER ((Vec4){ 0.20f, 0.40f, 0.65f, 0.95f })
#define FPS_MENU_COLOR_BTN_PRESS ((Vec4){ 0.15f, 0.32f, 0.52f, 0.95f })
#define FPS_MENU_COLOR_TEXT_NORMAL ((Vec4){ 0.80f, 0.85f, 0.90f, 1.0f })
#define FPS_MENU_COLOR_TEXT_HOVER ((Vec4){ 1.0f, 1.0f, 1.0f, 1.0f })
#define FPS_MENU_COLOR_TITLE ((Vec4){ 0.95f, 0.85f, 0.25f, 1.0f })
#define FPS_MENU_COLOR_SUBTITLE ((Vec4){ 0.70f, 0.75f, 0.80f, 1.0f })
#define FPS_MENU_COLOR_GAMEOVER ((Vec4){ 0.95f, 0.20f, 0.20f, 1.0f })
#define FPS_MENU_COLOR_VICTORY ((Vec4){ 0.25f, 0.90f, 0.35f, 1.0f })
#define FPS_MENU_COLOR_KEY_ACCENT ((Vec4){ 0.35f, 0.75f, 0.95f, 1.0f })

#define FPS_MENU_INDEX_NONE (-1)

#define FPS_MENU_F32_ZERO 0.0f
#define FPS_MENU_F32_HALF 0.5f
#define FPS_MENU_F32_ONE 1.0f
#define FPS_MENU_F32_TWO 2.0f
#define FPS_MENU_U32_ZERO 0U
#define FPS_MENU_U32_ONE 1U
#define FPS_MENU_U32_TWO 2U

#endif
