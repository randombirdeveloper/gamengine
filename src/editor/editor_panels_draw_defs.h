#ifndef EDITOR_EDITOR_PANELS_DRAW_DEFS_H
#define EDITOR_EDITOR_PANELS_DRAW_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define PANELS_DRAW_HEADER_HEIGHT ((int32_t)16)
#define PANELS_DRAW_ROW_HEIGHT ((int32_t)10)
#define PANELS_DRAW_PAD_X ((int32_t)4)
#define PANELS_DRAW_PAD_Y ((int32_t)3)
#define PANELS_DRAW_INDENT ((int32_t)8)
#define PANELS_DRAW_FONT_SCALE ((int32_t)1)
#define PANELS_DRAW_BORDER_THICK ((int32_t)1)

#define PANELS_COLOR_HEADER_BG ((uint32_t)0x28282DU)
#define PANELS_COLOR_HEADER_BORDER ((uint32_t)0x3E3E42U)
#define PANELS_COLOR_HEADER_TEXT ((uint32_t)0xEEEEEEU)
#define PANELS_COLOR_ACCENT_BLUE ((uint32_t)0x007ACCU)
#define PANELS_COLOR_TEXT_PRIMARY ((uint32_t)0xCCCCCCU)
#define PANELS_COLOR_TEXT_DIM ((uint32_t)0x777777U)
#define PANELS_COLOR_TEXT_KEYWORD ((uint32_t)0x569CD6U)
#define PANELS_COLOR_TEXT_VALUE ((uint32_t)0x4EC9B0U)
#define PANELS_COLOR_ROW_HOVER ((uint32_t)0x2A2D2EU)
#define PANELS_COLOR_ROW_SELECT ((uint32_t)0x094771U)
#define PANELS_COLOR_ROW_SELECT_BORDER ((uint32_t)0x1B84DFU)
#define PANELS_COLOR_TAG_DIR ((uint32_t)0xDCDCAAU)
#define PANELS_COLOR_TAG_FILE ((uint32_t)0x9CDCFEU)
#define PANELS_COLOR_LOG_INFO ((uint32_t)0x4CAF50U)
#define PANELS_COLOR_LOG_TIME ((uint32_t)0x808080U)
#define PANELS_COLOR_CURSOR_BODY ((uint32_t)0xFFFFFFU)
#define PANELS_COLOR_CURSOR_OUTLINE ((uint32_t)0x000000U)

#define PANELS_STR_HIERARCHY " HIERARCHY"
#define PANELS_STR_INSPECTOR " INSPECTOR"
#define PANELS_STR_ASSETS " ASSETS"
#define PANELS_STR_CONSOLE " CONSOLE"

#define PANELS_STR_NODE_ROOT "[SCN] MainScene"
#define PANELS_STR_NODE_CAM " |- [CAM] Camera2D"
#define PANELS_STR_NODE_PLAYER " |- [ENT] Player"
#define PANELS_STR_NODE_MAP " |- [MAP] DungeonFloor"
#define PANELS_STR_NODE_LIGHT " |- [LGT] TorchLight"
#define PANELS_STR_NODE_SPAWN " |- [SPN] EnemySpawner"

#define PANELS_STR_SEC_TRANSFORM "[Transform3D]"
#define PANELS_STR_POS_2D " Pos:  X:320.0 Y:180.0"
#define PANELS_STR_POS_3D " Pos:  X:0.0 Y:0.0 Z:0.0"
#define PANELS_STR_ROT " Rot:  0.0 deg"
#define PANELS_STR_SCALE " Scl:  1.0, 1.0"

#define PANELS_STR_SEC_CONTROLLER "[CharacterController]"
#define PANELS_STR_CTRL_MODE " Mode: Ground (2D/3D)"
#define PANELS_STR_CTRL_SPEED " Spd:  180.0  Spr: 320.0"
#define PANELS_STR_CTRL_STAMINA " Stam: 100/100 (OK)"

#define PANELS_STR_SEC_INVENTORY "[InventorySystem]"
#define PANELS_STR_INV_SLOTS " Slots: 16 / 32 Used"
#define PANELS_STR_INV_WEIGHT " Wgt:   4.5 / 50.0 kg"

#define PANELS_STR_ASSET_DIR_SCENES "[DIR] scenes/"
#define PANELS_STR_ASSET_DIR_TEXTURES "[DIR] textures/"
#define PANELS_STR_ASSET_DIR_SCRIPTS "[DIR] scripts/"
#define PANELS_STR_ASSET_DIR_MOVEMENTS "[DIR] movements/"
#define PANELS_STR_ASSET_FILE_SCENE "[SCN] main_level.scene"
#define PANELS_STR_ASSET_FILE_BP "[BP]  character.bp"
#define PANELS_STR_ASSET_FILE_TEX "[TEX] hero.png"
#define PANELS_STR_ASSET_FILE_SCRIPT "[SCR] player_movement.c"
#define PANELS_STR_ASSET_FILE_CAM "[SCR] camera_follow.c"

#define PANELS_STR_BREADCRUMB "Assets > scripts > movements"
#define PANELS_STR_RIGHT_CLICK_HINT "(Right-click to create script)"
#define PANELS_STR_LAYOUT_BTN "[Layout: 2 by 3]"

#define PANELS_STR_SEC_SCRIPT "[Script: player_movement.c]"
#define PANELS_STR_ATTR_SPEED " move_speed:   180.0"
#define PANELS_STR_ATTR_JUMP " jump_force:   350.0"
#define PANELS_STR_ATTR_STAMINA " stamina_cost: 15.0"
#define PANELS_STR_BTN_ADD_COMP "[+ Add Component]"

#define PANELS_STR_LOG_INIT "[INFO] Editor v1.0 Ready"
#define PANELS_STR_LOG_VIEW "[INFO] Viewport: 2D/3D Core"
#define PANELS_STR_LOG_ENT "[INFO] 6 Entities loaded"
#define PANELS_STR_LOG_KEYS "[INFO] F1:Game Space:Play"

#define PANELS_TOTAL_HIERARCHY_ITEMS ((size_t)6U)
#define PANELS_TOTAL_ASSET_ITEMS ((size_t)6U)
#define PANELS_TOTAL_LOG_ITEMS ((size_t)4U)
#define PANELS_DRAW_TOTAL_DIR_ITEMS_COUNT ((size_t)3U)
#define PANELS_CURSOR_POINTS_COUNT ((size_t)16U)

#define PANELS_DRAW_ZERO_I32 ((int32_t)0)
#define PANELS_DRAW_ONE_I32 ((int32_t)1)
#define PANELS_DRAW_TWO_I32 ((int32_t)2)
#define PANELS_DRAW_THREE_I32 ((int32_t)3)
#define PANELS_DRAW_FOUR_I32 ((int32_t)4)
#define PANELS_DRAW_FIVE_I32 ((int32_t)5)
#define PANELS_DRAW_SIX_I32 ((int32_t)6)
#define PANELS_DRAW_SEVEN_I32 ((int32_t)7)
#define PANELS_DRAW_ZERO_SZ ((size_t)0U)
#define PANELS_DRAW_ONE_SZ ((size_t)1U)

#endif
