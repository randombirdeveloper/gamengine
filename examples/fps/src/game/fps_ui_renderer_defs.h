#ifndef GAME_FPS_UI_RENDERER_DEFS_H
#define GAME_FPS_UI_RENDERER_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "math/vec4.h"

#define FPS_UI_VERTEX_SHADER "@shaders://spirv/ui_batch.vert.spv"
#define FPS_UI_FRAGMENT_SHADER "@shaders://spirv/ui_batch.frag.spv"
#define FPS_UI_FONT_REGULAR_PATH "@assets://fonts/noto_sans_regular.fnt"
#define FPS_UI_FONT_BOLD_PATH "@assets://fonts/noto_sans_bold.fnt"

#define FPS_UI_RGB_WHITE_MASK 0x00FFFFFFU
#define FPS_UI_ALPHA_BYTE_SHIFT 24U

#define FPS_UI_COLOR_WHITE ((Vec4){ 1.0f, 1.0f, 1.0f, 1.0f })
#define FPS_UI_COLOR_TEXT_DIM ((Vec4){ 0.72f, 0.75f, 0.80f, 1.0f })
#define FPS_UI_COLOR_PANEL_BG ((Vec4){ 0.05f, 0.06f, 0.09f, 0.78f })
#define FPS_UI_COLOR_HEALTH_BG ((Vec4){ 0.15f, 0.05f, 0.05f, 0.85f })
#define FPS_UI_COLOR_HEALTH_FILL ((Vec4){ 0.22f, 0.82f, 0.38f, 0.95f })
#define FPS_UI_COLOR_HEALTH_LOW ((Vec4){ 0.92f, 0.22f, 0.22f, 0.95f })
#define FPS_UI_COLOR_ARMOR_BG ((Vec4){ 0.04f, 0.12f, 0.22f, 0.85f })
#define FPS_UI_COLOR_ARMOR_FILL ((Vec4){ 0.25f, 0.65f, 0.95f, 0.90f })
#define FPS_UI_COLOR_HIT_MARKER ((Vec4){ 0.95f, 0.25f, 0.25f, 0.95f })
#define FPS_UI_COLOR_CROSSHAIR ((Vec4){ 1.0f, 1.0f, 1.0f, 0.85f })
#define FPS_UI_COLOR_TOOLTIP_KEY ((Vec4){ 0.95f, 0.85f, 0.25f, 1.0f })
#define FPS_UI_COLOR_ENEMY_BG ((Vec4){ 0.10f, 0.10f, 0.10f, 0.85f })
#define FPS_UI_COLOR_ENEMY_TRAIL ((Vec4){ 0.92f, 0.65f, 0.15f, 0.95f })
#define FPS_UI_COLOR_ENEMY_FILL ((Vec4){ 0.88f, 0.25f, 0.25f, 0.95f })
#define FPS_UI_COLOR_RELOAD_BG ((Vec4){ 0.15f, 0.12f, 0.05f, 0.85f })
#define FPS_UI_COLOR_RELOAD_BAR ((Vec4){ 0.95f, 0.75f, 0.20f, 0.95f })
#define FPS_UI_COLOR_MAG_ABSENT ((Vec4){ 0.95f, 0.20f, 0.20f, 1.0f })
#define FPS_UI_COLOR_TOOLTIP_LOCKED ((Vec4){ 0.92f, 0.35f, 0.20f, 0.95f })
#define FPS_UI_COLOR_NOISE ((Vec4){ 0.35f, 0.75f, 0.95f, 0.85f })
#define FPS_UI_COLOR_NOISE_BG ((Vec4){ 0.08f, 0.12f, 0.18f, 0.75f })
#define FPS_UI_COLOR_VICTORY ((Vec4){ 0.25f, 0.90f, 0.35f, 1.0f })
#define FPS_UI_COLOR_GAMEOVER ((Vec4){ 0.95f, 0.20f, 0.20f, 1.0f })
#define FPS_UI_COLOR_DIM_OVERLAY ((Vec4){ 0.0f, 0.0f, 0.0f, 0.55f })

#define FPS_UI_MAX_BATCH_QUADS 2048U
#define FPS_UI_QUEUE_CAP 512U
#define FPS_UI_CMD_CAP 1024U

#define FPS_UI_CROSSHAIR_HALF_LEN 8.0f
#define FPS_UI_CROSSHAIR_THICK 2.0f
#define FPS_UI_HIT_MARKER_LEN 6.0f
#define FPS_UI_HIT_MARKER_OFFSET 4.0f
#define FPS_UI_BAR_WIDTH 180.0f
#define FPS_UI_BAR_HEIGHT 14.0f
#define FPS_UI_ENEMY_BAR_W 64.0f
#define FPS_UI_ENEMY_BAR_H 6.0f
#define FPS_UI_MARGIN_LEFT 28.0f
#define FPS_UI_MARGIN_BOTTOM 28.0f
#define FPS_UI_MARGIN_RIGHT 28.0f
#define FPS_UI_MARGIN_TOP 28.0f
#define FPS_UI_TOOLTIP_PANEL_PAD 10.0f
#define FPS_UI_STATUS_W 220.0f
#define FPS_UI_STATUS_H 70.0f
#define FPS_UI_WEAPON_CARD_W 200.0f
#define FPS_UI_WEAPON_CARD_H 60.0f
#define FPS_UI_TEXT_LINE_H 18.0f
#define FPS_UI_KEYCAP_W 24.0f
#define FPS_UI_KEYCAP_H 20.0f
#define FPS_UI_BANNER_W 300.0f
#define FPS_UI_BANNER_H 50.0f
#define FPS_UI_BANNER_Y_OFFSET 120.0f
#define FPS_UI_PAUSE_W 260.0f
#define FPS_UI_PAUSE_H 180.0f

#define FPS_UI_TEXT_BUF_SIZE 64U
#define FPS_UI_HEALTH_LOW_THRESHOLD 25U

#define FPS_UI_WEAPON_NAME_AK47 "AK-47"
#define FPS_UI_WEAPON_NAME_P90 "P90"
#define FPS_UI_WEAPON_NAME_GLOCK "GLOCK"
#define FPS_UI_WEAPON_NAME_KNIFE "KNIFE"
#define FPS_UI_WEAPON_NAME_SHOTGUN "SHOTGUN"
#define FPS_UI_WEAPON_NAME_UNKNOWN "WEAPON"

#define FPS_UI_STANCE_STAND "STAND"
#define FPS_UI_STANCE_CROUCH "CROUCH"
#define FPS_UI_STANCE_PRONE "PRONE"

#define FPS_UI_TEXT_VICTORY "VICTORY"
#define FPS_UI_TEXT_GAMEOVER "GAME OVER"
#define FPS_UI_TEXT_PAUSED "PAUSED"
#define FPS_UI_TEXT_RELOADING "RELOAD"
#define FPS_UI_TEXT_MELEE "MELEE"
#define FPS_UI_TEXT_MAG_ABSENT "NO MAG"
#define FPS_UI_RELOAD_BAR_H 4.0f
#define FPS_UI_RELOAD_BAR_PAD 8.0f

#define FPS_UI_FMT_HP "HP %u"
#define FPS_UI_FMT_AMMO "%u / %u"
#define FPS_UI_FMT_SCORE "SCORE %u"
#define FPS_UI_FMT_KILLS "KILLS %u"
#define FPS_UI_FMT_NOISE "NOISE %u"
#define FPS_UI_FMT_SLASH "/"
#define FPS_UI_FMT_STR "%s"
#define FPS_UI_CHAR_NULL '\0'

#define FPS_UI_F32_ZERO 0.0f
#define FPS_UI_F32_HALF 0.5f
#define FPS_UI_F32_ONE 1.0f
#define FPS_UI_F32_TWO 2.0f
#define FPS_UI_INK_EPSILON 0.5f
#define FPS_UI_F32_LARGE 1000000.0f
#define FPS_UI_U32_ZERO 0U
#define FPS_UI_U32_ONE 1U
#define FPS_UI_U32_TWO 2U
#define FPS_UI_U32_FOUR 4U
#define FPS_UI_U32_HUNDRED 100U
#define FPS_UI_U64_ZERO 0ULL
#define FPS_UI_COLOR_FLASHBANG (Vec4){1.0f, 1.0f, 1.0f, 1.0f}

#endif
