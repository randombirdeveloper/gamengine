#ifndef EDITOR_EDITOR_PANELS_DRAW_DEFS_H
#define EDITOR_EDITOR_PANELS_DRAW_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define PANELS_DRAW_HEADER_HEIGHT ((int32_t)16)
#define PANELS_DRAW_ROW_HEIGHT ((int32_t)11)
#define PANELS_DRAW_PAD_X ((int32_t)4)
#define PANELS_DRAW_PAD_Y ((int32_t)3)
#define PANELS_DRAW_INDENT ((int32_t)8)
#define PANELS_DRAW_FONT_SCALE ((int32_t)1)
#define PANELS_DRAW_BORDER_THICK ((int32_t)1)

#define PANELS_COLOR_HEADER_BG ((uint32_t)0x28282DU)
#define PANELS_COLOR_HEADER_BORDER ((uint32_t)0x3E3E42U)
#define PANELS_COLOR_HEADER_TEXT ((uint32_t)0xEEEEEEU)
#define PANELS_COLOR_ACCENT_BLUE ((uint32_t)0x007ACCU)
#define PANELS_COLOR_PREFAB_BLUE ((uint32_t)0x4DA6FFU)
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
#define PANELS_COLOR_TREE_BG ((uint32_t)0x222225U)
#define PANELS_COLOR_TREE_SELECT ((uint32_t)0x2A4B6EU)

#define PANELS_STR_HIERARCHY " Hierarchy     [+ Entity]       Q - All"
#define PANELS_STR_INSPECTOR " Inspector (ECS Reflection)"
#define PANELS_STR_ASSETS " [VFS Browser]  Console   Mount: @assets"
#define PANELS_STR_CONSOLE " ENGINE CONSOLE"

#define PANELS_STR_NODE_SCIENTIST "> Hero_Knight [Entity #0]"
#define PANELS_STR_NODE_CANVAS "> Dungeon_HUD_Canvas [Entity #1]"
#define PANELS_STR_NODE_MAIN_CAM "  Main_Camera [CameraComponent]"
#define PANELS_STR_NODE_DIR_LIGHT "  Torch_Light [PointLight]"
#define PANELS_STR_NODE_FLY_CAM "  Enemy_Goblin [RigidBody2D]"
#define PANELS_STR_NODE_NEW_OBJ1 "  + Entity_Spawned_5"
#define PANELS_STR_NODE_NEW_OBJ2 "  + Entity_Spawned_6"
#define PANELS_STR_NODE_NEW_OBJ3 "  + Entity_Spawned_7"
#define PANELS_STR_NODE_NEW_OBJ4 "  + Entity_Spawned_8"
#define PANELS_STR_NODE_NEW_OBJ5 "  + Entity_Spawned_9"
#define PANELS_STR_NODE_NEW_OBJ6 "  + Entity_Spawned_10"
#define PANELS_STR_NODE_NEW_OBJ7 "  + Entity_Spawned_11"

#define PANELS_STR_INSP_ASSET_TITLE "[VFS] @scenes://main.scene"
#define PANELS_STR_INSP_OPEN_BTN " [Load Scene in EcsWorld]"
#define PANELS_STR_INSP_PLAT_TITLE "Registered Engine Subsystems:"
#define PANELS_STR_PLAT_ANY " [x] EcsWorld SparseSet Pool"
#define PANELS_STR_PLAT_EDITOR " [x] World2D & World3D Physics"
#define PANELS_STR_PLAT_STANDALONE " [x] SDL3 RHI RenderGraph"
#define PANELS_STR_PLAT_WEB " [x] FrameArena Hot-Loop (0 OS Heap)"
#define PANELS_STR_PLAT_IOS " [x] VFS Mounts (@assets, @scenes)"
#define PANELS_STR_PLAT_ANDROID " [x] PropertyReflection Registry"
#define PANELS_STR_PLAT_WEBGL " [x] BlueprintVM Bytecode"
#define PANELS_STR_PLAT_WS " [x] Spatial Audio Mixer"
#define PANELS_STR_PLAT_TIZEN " [x] HotReload FileWatcher"
#define PANELS_STR_INSP_ACTIONS " [Revert Scene]            [Save Scene]"

#define PANELS_STR_INSP_ENT_TITLE " [x] Hero_Knight           [Active]"
#define PANELS_STR_INSP_NEW_TITLE " [x] ECS_Entity            [Active]"
#define PANELS_STR_INSP_TAG_LAYER " Tag: Player           Layer: Default"
#define PANELS_STR_SEC_TRANSFORM " Transform3D"
#define PANELS_STR_POS_2D "  Position:  X:-192.0 Y:0.00   Z:0.00"
#define PANELS_STR_POS_3D "  Position:  X:0.00   Y:1.00   Z:0.00"
#define PANELS_STR_ROT "  Rotation:  X:0.00   Y:0.00   Z:0.00"
#define PANELS_STR_SCALE "  Scale:     X:1.00   Y:1.00   Z:1.00"

#define PANELS_STR_SEC_CONTROLLER " RigidBody2D & Collider2D"
#define PANELS_STR_CTRL_SPEED "  Mass: 1.0  Gravity: 1.0  Box: 28x28"
#define PANELS_STR_SEC_SCRIPT " Blueprint: @scripts://hero_logic.bp"
#define PANELS_STR_BTN_ADD_COMP " [+ Attach ECS Component]"

#define PANELS_STR_TREE_ASSETS "@assets://"
#define PANELS_STR_TREE_ANIM "  animations/"
#define PANELS_STR_TREE_AUDIO "  audio/"
#define PANELS_STR_TREE_MATS "  configs/"
#define PANELS_STR_TREE_MODELS "  locales/"
#define PANELS_STR_TREE_PLUGINS "> scenes/ [Mounted]"
#define PANELS_STR_TREE_PREFABS "  prefabs/"
#define PANELS_STR_TREE_SCENES "  shaders/"
#define PANELS_STR_TREE_SCRIPTS "  scripts/"
#define PANELS_STR_TREE_TEX "  textures/"

#define PANELS_STR_GRID_ROW1 "[SCN] main.scene     [SCN] dungeon.scene  [SCN] autosave.scene"
#define PANELS_STR_GRID_ROW2 "[CFG] engine.ini     [CFG] input_map.ini  [LOC] en_US.loc"
#define PANELS_STR_GRID_ROW3 "[TEX] hero.png       [TEX] tiles.png      [AUD] theme.wav"
#define PANELS_STR_PROJECT_STATUS "@scenes://main.scene (VFS Mounted)             [---O---]"

#define PANELS_STR_LOG_INIT "[INFO] C17 Engine & EcsWorld Initialized"
#define PANELS_STR_LOG_VIEW "[INFO] Viewport: Dimension-Agnostic Vec3/Mat4"
#define PANELS_STR_LOG_ENT "[INFO] Scene: @scenes://main.scene synced"
#define PANELS_STR_LOG_KEYS "[INFO] F1:Overlay Space:Play N:Spawn Del:Remove"

#define PANELS_TOTAL_HIERARCHY_ITEMS ((size_t)12U)
#define PANELS_BASE_HIERARCHY_ITEMS ((size_t)5U)
#define PANELS_TOTAL_TREE_ITEMS ((size_t)10U)
#define PANELS_TOTAL_GRID_ITEMS ((size_t)3U)
#define PANELS_TOTAL_LOG_ITEMS ((size_t)4U)
#define PANELS_TOTAL_PLAT_ITEMS ((size_t)9U)
#define PANELS_CURSOR_POINTS_COUNT ((size_t)16U)

#define PANELS_TREE_SPLIT_WIDTH ((int32_t)140)
#define PANELS_ASSET_SPECIAL_ID ((uint32_t)99U)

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
