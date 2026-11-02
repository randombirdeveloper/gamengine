#ifndef GAME_FPS_VIEW_DEFS_H
#define GAME_FPS_VIEW_DEFS_H

#include <stdint.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"

#define FPS_VIEW_DEFAULT_WIDTH           1280U
#define FPS_VIEW_DEFAULT_HEIGHT          720U
#define FPS_VIEW_MIN_HUD_W               400U
#define FPS_VIEW_MIN_HUD_H               300U

#define FPS_VIEW_DEPTH_MAX               10000.0f
#define FPS_VIEW_DEPTH_NEAR_PLANE        0.18f
#define FPS_VIEW_FOV_DEFAULT_DEG         65.0f
#define FPS_VIEW_FOV_ADS_DEG             42.0f
#define FPS_VIEW_DEG_TO_RAD              0.0174532925f
#define FPS_VIEW_HALF_FACTOR             0.5f

#define FPS_VIEW_F32_ZERO                0.0f
#define FPS_VIEW_F32_ONE                 1.0f
#define FPS_VIEW_F32_TWO                 2.0f
#define FPS_VIEW_F32_EPSILON             0.0001f
#define FPS_VIEW_LIGHT_DIR_X             0.4f
#define FPS_VIEW_LIGHT_DIR_Y             0.8f
#define FPS_VIEW_LIGHT_DIR_Z             0.4f

#define FPS_VIEW_EYE_STAND               1.65f
#define FPS_VIEW_EYE_CROUCH              0.95f
#define FPS_VIEW_EYE_PRONE               0.35f
#define FPS_VIEW_EYE_SNEAK               1.55f
#define FPS_VIEW_TPS_DIST                3.20f
#define FPS_VIEW_TPS_HEIGHT_OFF          0.30f
#define FPS_VIEW_TPS_SHOULDER_OFF        0.65f

#define FPS_VIEW_COLOR_SKY_TOP           0xFF080C14U
#define FPS_VIEW_COLOR_SKY_BOTTOM        0xFF111827U
#define FPS_VIEW_COLOR_FLOOR_A           0xFF0F172AU
#define FPS_VIEW_COLOR_FLOOR_B           0xFF1E293BU
#define FPS_VIEW_COLOR_WALL_BASE         0xFF334155U
#define FPS_VIEW_COLOR_WALL_ACCENT       0xFF475569U
#define FPS_VIEW_COLOR_DOOR              0xFF64748BU
#define FPS_VIEW_COLOR_CROSSHAIR         0xFF22D3EEU
#define FPS_VIEW_COLOR_HITMARKER         0xFFEF4444U
#define FPS_VIEW_COLOR_HP_BAR            0xFF10B981U
#define FPS_VIEW_COLOR_ARMOR_BAR         0xFF3B82F6U
#define FPS_VIEW_COLOR_STAMINA_BAR       0xFFF59E0BU
#define FPS_VIEW_COLOR_BAR_BG            0xFF0F172AU
#define FPS_VIEW_COLOR_CARD_BG           0xEE090D16U
#define FPS_VIEW_COLOR_CARD_BORDER       0xFF1E293BU
#define FPS_VIEW_COLOR_FOG               0xFF080C14U
#define FPS_VIEW_COLOR_OPAQUE_MASK       0xFF000000U
#define FPS_VIEW_COLOR_BANNER_BG         0xF0050811U
#define FPS_VIEW_COLOR_ENEMY_BAR_BG      0xFF450A0AU
#define FPS_VIEW_COLOR_ENEMY_BAR_BORDER  0xFF050811U
#define FPS_VIEW_COLOR_STANCE_STAND      0xFF38BDF8U
#define FPS_VIEW_COLOR_STANCE_CROUCH     0xFFFBBF24U
#define FPS_VIEW_COLOR_STANCE_PRONE      0xFFA855F7U
#define FPS_VIEW_COLOR_SLOT_INACTIVE     0xFF334155U

#define FPS_VIEW_COLOR_ZOMBIE_BODY       0xFF334155U
#define FPS_VIEW_COLOR_ZOMBIE_HEAD       0xFF475569U
#define FPS_VIEW_COLOR_CRAWLER_BODY      0xFF581C87U
#define FPS_VIEW_COLOR_TANK_BODY         0xFF7F1D1DU

#define FPS_VIEW_BYTE_SHIFT_RED          16U
#define FPS_VIEW_BYTE_SHIFT_GREEN        8U
#define FPS_VIEW_BYTE_MASK               0xFFU
#define FPS_VIEW_BYTE_MAX_F32            255.0f

#define FPS_VIEW_LIGHT_AMBIENT           0.30f
#define FPS_VIEW_LIGHT_DIFFUSE           0.70f
#define FPS_VIEW_LIGHT_MIN               0.20f
#define FPS_VIEW_LIGHT_MAX               1.25f
#define FPS_VIEW_FACE_LIGHT_FRONT        0.85f
#define FPS_VIEW_FACE_LIGHT_BACK         0.45f
#define FPS_VIEW_FACE_LIGHT_LEFT         0.60f
#define FPS_VIEW_FACE_LIGHT_RIGHT        0.70f
#define FPS_VIEW_FACE_LIGHT_BOTTOM       0.20f
#define FPS_VIEW_FOG_START               22.0f
#define FPS_VIEW_FOG_END                 85.0f
#define FPS_VIEW_FOG_MAX                 0.88f

#define FPS_VIEW_CORN_0                  ((size_t)0U)
#define FPS_VIEW_CORN_1                  ((size_t)1U)
#define FPS_VIEW_CORN_2                  ((size_t)2U)
#define FPS_VIEW_CORN_3                  ((size_t)3U)
#define FPS_VIEW_CORN_4                  ((size_t)4U)
#define FPS_VIEW_CORN_5                  ((size_t)5U)
#define FPS_VIEW_CORN_6                  ((size_t)6U)
#define FPS_VIEW_CORN_7                  ((size_t)7U)

#define FPS_VIEW_HORIZON_FACTOR          4.2f
#define FPS_VIEW_GRID_DIV_X              64U
#define FPS_VIEW_GRID_DIV_Y              32U
#define FPS_VIEW_GRID_MOD                2U
#define FPS_VIEW_Z_EST_OFFSET            0.05f
#define FPS_VIEW_Z_EST_SCALE             3.5f

#define FPS_VIEW_SHADOW_RAD_X            0.70f
#define FPS_VIEW_SHADOW_RAD_Z            0.55f
#define FPS_VIEW_SHADOW_GROUND_Y         0.02f
#define FPS_VIEW_SHADOW_MIN_RAD          2
#define FPS_VIEW_SHADOW_MAX_RAD          120
#define FPS_VIEW_SHADOW_DEPTH_BIAS       0.15f
#define FPS_VIEW_SHADOW_FACTOR_BASE      0.55f
#define FPS_VIEW_SHADOW_FACTOR_RANGE     0.40f

#define FPS_VIEW_ROOM_WALL_H             3.6f
#define FPS_VIEW_ROOM_WALL_HALF_H        1.8f
#define FPS_VIEW_ROOM_WALL_THICK         0.25f
#define FPS_VIEW_ROOM_FLR_THICK          0.1f
#define FPS_VIEW_DOOR_SZ_X               1.8f
#define FPS_VIEW_DOOR_SZ_Y               2.4f
#define FPS_VIEW_DOOR_SZ_Z               0.20f
#define FPS_VIEW_DOOR_POS_Y              1.2f

#define FPS_VIEW_TANK_SZ_X               1.2f
#define FPS_VIEW_TANK_SZ_Y               2.2f
#define FPS_VIEW_TANK_SZ_Z               0.9f
#define FPS_VIEW_CRAWLER_SZ_X            0.9f
#define FPS_VIEW_CRAWLER_SZ_Y            0.6f
#define FPS_VIEW_CRAWLER_SZ_Z            0.9f
#define FPS_VIEW_ZOMBIE_SZ_X             0.7f
#define FPS_VIEW_ZOMBIE_SZ_Y             1.7f
#define FPS_VIEW_ZOMBIE_SZ_Z             0.5f
#define FPS_VIEW_HEAD_SZ                 0.45f
#define FPS_VIEW_HEAD_OFFSET_Y           0.20f

#define FPS_VIEW_VM_OFFSET_X             240
#define FPS_VIEW_VM_OFFSET_Y             180
#define FPS_VIEW_VM_ADS_OFF_X            20
#define FPS_VIEW_VM_ADS_OFF_Y            40
#define FPS_VIEW_VM_BOB_FREQ             8.0f
#define FPS_VIEW_VM_BOB_MOVE             6.0f
#define FPS_VIEW_VM_BOB_IDLE             1.5f
#define FPS_VIEW_VM_W                    180
#define FPS_VIEW_VM_H                    160
#define FPS_VIEW_VM_BARREL_X0            40
#define FPS_VIEW_VM_BARREL_X1            70
#define FPS_VIEW_VM_BARREL_Y0            10
#define FPS_VIEW_VM_BARREL_Y1            140
#define FPS_VIEW_VM_BODY_X0              30
#define FPS_VIEW_VM_BODY_X1              80
#define FPS_VIEW_VM_BODY_Y0              60
#define FPS_VIEW_VM_BODY_Y1              120
#define FPS_VIEW_VM_GRIP_X0              50
#define FPS_VIEW_VM_GRIP_X1              60
#define FPS_VIEW_VM_GRIP_Y0              0
#define FPS_VIEW_VM_GRIP_Y1              60

#define FPS_VIEW_HIT_FLASH_DURATION      0.22f
#define FPS_VIEW_FIXED_DELTA_SEC         0.0166667f

#define FPS_VIEW_CROSSHAIR_SIZE          10
#define FPS_VIEW_CROSSHAIR_GAP           5
#define FPS_VIEW_CROSSHAIR_THICK         2
#define FPS_VIEW_CROSSHAIR_HIT_MIN       3
#define FPS_VIEW_CROSSHAIR_HIT_MAX       8

#define FPS_VIEW_HUD_MARGIN              16
#define FPS_VIEW_BAR_WIDTH               180
#define FPS_VIEW_BAR_HEIGHT              12
#define FPS_VIEW_HUD_CARD_PAD            16
#define FPS_VIEW_HUD_CARD_H              68
#define FPS_VIEW_HUD_HP_Y                10
#define FPS_VIEW_HUD_STA_Y               30
#define FPS_VIEW_HUD_STANCE_Y            48
#define FPS_VIEW_HUD_STANCE_W            48
#define FPS_VIEW_HUD_STANCE_H            12

#define FPS_VIEW_HUD_RIGHT_W             210
#define FPS_VIEW_HUD_RIGHT_H             76
#define FPS_VIEW_HUD_AMMO_Y              12
#define FPS_VIEW_HUD_AMMO_H              14
#define FPS_VIEW_HUD_SLOT_Y              36
#define FPS_VIEW_HUD_SLOT_W              28
#define FPS_VIEW_HUD_SLOT_H              8
#define FPS_VIEW_HUD_SLOT_STEP           36
#define FPS_VIEW_HUD_PAD_4               4
#define FPS_VIEW_HUD_PAD_12              12
#define FPS_VIEW_HUD_PAD_24              24

#define FPS_VIEW_HUD_KILL_X_OFF          150
#define FPS_VIEW_HUD_KILL_W              134
#define FPS_VIEW_HUD_KILL_H              34
#define FPS_VIEW_HUD_KILL_PIP_MAX        10U
#define FPS_VIEW_HUD_KILL_PIP_W          8
#define FPS_VIEW_HUD_KILL_PIP_H          10
#define FPS_VIEW_HUD_KILL_PIP_STEP       12

#define FPS_VIEW_ENEMY_BAR_HEAD_OFF      1.85f
#define FPS_VIEW_ENEMY_BAR_MAX_DIST      35.0f
#define FPS_VIEW_ENEMY_BAR_DIST_SCALE    48.0f
#define FPS_VIEW_ENEMY_BAR_DIST_COEFF    0.15f
#define FPS_VIEW_ENEMY_BAR_DIST_BASE     0.6f
#define FPS_VIEW_ENEMY_BAR_MIN_W         16
#define FPS_VIEW_ENEMY_BAR_MAX_W         80
#define FPS_VIEW_ENEMY_BAR_H             5

#define FPS_VIEW_BANNER_W                460
#define FPS_VIEW_BANNER_H                90
#define FPS_VIEW_BANNER_STRIPE_Y         40
#define FPS_VIEW_BANNER_STRIPE_H         8
#define FPS_VIEW_BANNER_VICTORY_PAD      20
#define FPS_VIEW_BANNER_OVER_PAD         40

#define FPS_VIEW_COLOR_TEXT_WHITE        0xFFF8FAFCU
#define FPS_VIEW_COLOR_TEXT_YELLOW       0xFFFDE047U
#define FPS_VIEW_COLOR_TEXT_MUTED        0xFF94A3B8U
#define FPS_VIEW_COLOR_TEXT_RED          0xFFEF4444U
#define FPS_VIEW_COLOR_TEXT_GREEN        0xFF22C55EU
#define FPS_VIEW_COLOR_PAUSE_BG          0xEA050811U
#define FPS_VIEW_PAUSE_MENU_W            420
#define FPS_VIEW_PAUSE_MENU_H            190
#define FPS_VIEW_PAUSE_TITLE_Y           20
#define FPS_VIEW_PAUSE_OPT_X_OFF         60
#define FPS_VIEW_PAUSE_RESUME_Y          70
#define FPS_VIEW_PAUSE_RESTART_Y         100
#define FPS_VIEW_PAUSE_SLOTS_Y           130
#define FPS_VIEW_PAUSE_HINT_Y            160
#define FPS_VIEW_PAUSE_HINT_X_OFF        20
#define FPS_VIEW_HUD_TXT_HP_X            24
#define FPS_VIEW_HUD_TXT_HP_Y            4
#define FPS_VIEW_HUD_TXT_NAME_Y          48
#define FPS_VIEW_HUD_TXT_AMMO_X          44
#define FPS_VIEW_HUD_TXT_SLASH_X         64
#define FPS_VIEW_HUD_TXT_RES_X           74
#define FPS_VIEW_HUD_TXT_AMMO_Y          56
#define FPS_VIEW_HUD_TXT_SCORE_X         64
#define FPS_VIEW_HUD_TXT_SCORE_VAL_X     104
#define FPS_VIEW_HUD_BOTTOM_HINT_Y       14
#define FPS_VIEW_BANNER_TEXT_TITLE_Y     18
#define FPS_VIEW_BANNER_TEXT_SUB_Y       58
#define FPS_VIEW_BANNER_VIC_TITLE_X      40
#define FPS_VIEW_BANNER_VIC_SUB_X        90
#define FPS_VIEW_BANNER_OVER_TITLE_X     120
#define FPS_VIEW_BANNER_OVER_SUB_X       100

#define FPS_VIEW_STR_HP                  "HP:"
#define FPS_VIEW_STR_STAND               "STAND"
#define FPS_VIEW_STR_CROUCH              "CROUCH"
#define FPS_VIEW_STR_PRONE               "PRONE"
#define FPS_VIEW_STR_SNEAK               "SNEAK"
#define FPS_VIEW_STR_KILLS               "KILLS:"
#define FPS_VIEW_STR_SCORE               "SCORE:"
#define FPS_VIEW_STR_AMMO                "AMMO:"
#define FPS_VIEW_STR_SLASH               "/"
#define FPS_VIEW_STR_RELOADING           "RELOADING..."
#define FPS_VIEW_STR_MELEE               "MELEE"
#define FPS_VIEW_STR_AK47                "AK-47"
#define FPS_VIEW_STR_P90                 "P90"
#define FPS_VIEW_STR_GLOCK               "GLOCK"
#define FPS_VIEW_STR_KNIFE               "KNIFE"
#define FPS_VIEW_STR_SHOTGUN             "SPAS-12"
#define FPS_VIEW_STR_CONTROLS_HINT       "[WASD]MOVE [LMB]FIRE [R]RELOAD [C]CROUCH [Z]PRONE [E]DOOR [ESC]PAUSE"
#define FPS_VIEW_STR_VICTORY_TITLE       "MISSION COMPLETE"
#define FPS_VIEW_STR_VICTORY_SUB         "ALL THREATS ELIMINATED"
#define FPS_VIEW_STR_GAMEOVER_TITLE      "GAME OVER"
#define FPS_VIEW_STR_GAMEOVER_SUB        "PRESS [R] TO RESTART"
#define FPS_VIEW_STR_PAUSE_TITLE         "=== PAUSED ==="
#define FPS_VIEW_STR_PAUSE_RESUME        "[ESC] RESUME"
#define FPS_VIEW_STR_PAUSE_RESTART       "[R] RESTART MISSION"
#define FPS_VIEW_STR_PAUSE_SLOTS         "[1-5] WEAPONS"

#endif
