#ifndef GAME_FPS_UI_CARDS_DEFS_H
#define GAME_FPS_UI_CARDS_DEFS_H

#include "math/vec4.h"

typedef enum FpsUiIconType {
    FPS_UI_ICON_SKULL = 0,
    FPS_UI_ICON_STAR = 1,
    FPS_UI_ICON_COIN = 2,
    FPS_UI_ICON_ARMOR = 3,
    FPS_UI_ICON_HEALTH = 4,
    FPS_UI_ICON_CLOCK = 5,
    FPS_UI_ICON_COUNT = 6
} FpsUiIconType;

#define FPS_UI_CARD_COLOR_BG ((Vec4){ 0.07f, 0.09f, 0.13f, 0.88f })
#define FPS_UI_CARD_COLOR_BORDER ((Vec4){ 0.22f, 0.28f, 0.36f, 0.70f })
#define FPS_UI_CARD_COLOR_ACCENT_KILLS ((Vec4){ 0.92f, 0.26f, 0.26f, 0.95f })
#define FPS_UI_CARD_COLOR_ACCENT_SCORE ((Vec4){ 0.96f, 0.82f, 0.22f, 0.95f })
#define FPS_UI_CARD_COLOR_ACCENT_CASH ((Vec4){ 0.22f, 0.88f, 0.44f, 0.95f })
#define FPS_UI_CARD_COLOR_ACCENT_ARMOR ((Vec4){ 0.26f, 0.65f, 0.95f, 0.95f })
#define FPS_UI_CARD_COLOR_ACCENT_HEALTH ((Vec4){ 0.95f, 0.22f, 0.32f, 0.95f })
#define FPS_UI_CARD_COLOR_TEXT_TITLE ((Vec4){ 0.65f, 0.72f, 0.80f, 0.85f })
#define FPS_UI_CARD_COLOR_TEXT_VALUE ((Vec4){ 0.98f, 0.98f, 1.00f, 1.00f })
#define FPS_UI_CARD_COLOR_ICON_BASE ((Vec4){ 0.94f, 0.95f, 0.98f, 0.95f })
#define FPS_UI_CARD_COLOR_ICON_DARK ((Vec4){ 0.06f, 0.07f, 0.10f, 0.92f })
#define FPS_UI_CARD_COLOR_GOLD_BRIGHT ((Vec4){ 1.00f, 0.92f, 0.45f, 1.00f })
#define FPS_UI_CARD_COLOR_GOLD_DARK ((Vec4){ 0.78f, 0.60f, 0.12f, 0.95f })

#define FPS_UI_CARD_ACCENT_BAR_W 3.0f
#define FPS_UI_CARD_BORDER_THICK 1.0f
#define FPS_UI_CARD_ICON_PAD 4.0f
#define FPS_UI_CARD_ICON_SIZE 14.0f
#define FPS_UI_CARD_LABEL_OFFSET_X 22.0f
#define FPS_UI_CARD_GAP 5.0f

#define FPS_UI_CARD_FMT_KILLS "%u"
#define FPS_UI_CARD_FMT_SCORE "%u"
#define FPS_UI_CARD_FMT_CASH "$%u"
#define FPS_UI_CARD_LABEL_KILLS "KILLS"
#define FPS_UI_CARD_LABEL_SCORE "SCORE"
#define FPS_UI_CARD_LABEL_CASH "CASH"

#define FPS_UI_CARD_U32_ZERO 0U
#define FPS_UI_CARD_U32_ONE 1U
#define FPS_UI_CARD_U32_TWO 2U
#define FPS_UI_CARD_BUF_SIZE 32U
#define FPS_UI_CARD_F32_ZERO 0.0f
#define FPS_UI_CARD_F32_HALF 0.5f
#define FPS_UI_CARD_F32_ONE 1.0f
#define FPS_UI_CARD_F32_TWO 2.0f

#endif
