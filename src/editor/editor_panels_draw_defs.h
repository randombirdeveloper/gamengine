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

#define PANELS_STR_HIERARCHY " Hierarchy     [Create v]        Q - All"
#define PANELS_STR_INSPECTOR " Inspector"
#define PANELS_STR_ASSETS " [Project]  Console       Create v  Q-All"
#define PANELS_STR_CONSOLE " CONSOLE"

#define PANELS_STR_NODE_SCIENTIST "> CharacterScientist"
#define PANELS_STR_NODE_CANVAS "> ControlRoomCanvas"
#define PANELS_STR_NODE_MAIN_CAM "  Main Camera"
#define PANELS_STR_NODE_DIR_LIGHT "  Directional Light"
#define PANELS_STR_NODE_FLY_CAM "  FlyThroughCamera"
#define PANELS_STR_NODE_NEW_OBJ1 "  + GameObject (New)"
#define PANELS_STR_NODE_NEW_OBJ2 "  + PointLight (New)"
#define PANELS_STR_NODE_NEW_OBJ3 "  + CubeMesh (New)"
#define PANELS_STR_NODE_NEW_OBJ4 "  + ParticleSystem"
#define PANELS_STR_NODE_NEW_OBJ5 "  + AudioSource (New)"
#define PANELS_STR_NODE_NEW_OBJ6 "  + CanvasUI (New)"
#define PANELS_STR_NODE_NEW_OBJ7 "  + Rigidbody (New)"

#define PANELS_STR_INSP_ASSET_TITLE "[File] 2 Default Assets Settings"
#define PANELS_STR_INSP_OPEN_BTN " [Open]"
#define PANELS_STR_INSP_PLAT_TITLE "Select platforms for plugin:"
#define PANELS_STR_PLAT_ANY " [ ] Any Platform"
#define PANELS_STR_PLAT_EDITOR " [x] Editor"
#define PANELS_STR_PLAT_STANDALONE " [x] Standalone"
#define PANELS_STR_PLAT_WEB " [ ] WebPlayer"
#define PANELS_STR_PLAT_IOS " [x] iOS"
#define PANELS_STR_PLAT_ANDROID " [x] Android"
#define PANELS_STR_PLAT_WEBGL " [ ] WebGL"
#define PANELS_STR_PLAT_WS " [ ] Windows Store Apps"
#define PANELS_STR_PLAT_TIZEN " [ ] Tizen"
#define PANELS_STR_INSP_ACTIONS " [Revert]                  [Apply]"

#define PANELS_STR_INSP_ENT_TITLE " [x] CharacterScientist     [Static]"
#define PANELS_STR_INSP_NEW_TITLE " [x] GameObject (New)       [Static]"
#define PANELS_STR_INSP_TAG_LAYER " Tag: Player           Layer: Default"
#define PANELS_STR_SEC_TRANSFORM " Transform3D"
#define PANELS_STR_POS_2D "  Position:  X:320.0  Y:180.0  Z:0.0"
#define PANELS_STR_POS_3D "  Position:  X:0.00   Y:0.00   Z:0.00"
#define PANELS_STR_ROT "  Rotation:  X:0.00   Y:0.00   Z:0.00"
#define PANELS_STR_SCALE "  Scale:     X:1.00   Y:1.00   Z:1.00"

#define PANELS_STR_SEC_CONTROLLER " CharacterController"
#define PANELS_STR_CTRL_SPEED "  Speed: 5.0  Jump: 8.0  Slope: 45.0"
#define PANELS_STR_SEC_SCRIPT " Script: CharacterScientist.cs"
#define PANELS_STR_BTN_ADD_COMP " [+ Add Component]"

#define PANELS_STR_TREE_ASSETS "Assets"
#define PANELS_STR_TREE_ANIM "  Animations"
#define PANELS_STR_TREE_AUDIO "  Audio"
#define PANELS_STR_TREE_MATS "  Materials"
#define PANELS_STR_TREE_MODELS "  Models"
#define PANELS_STR_TREE_PLUGINS "> Plugins [Selected]"
#define PANELS_STR_TREE_PREFABS "  Prefabs"
#define PANELS_STR_TREE_SCENES "  Scenes"
#define PANELS_STR_TREE_SCRIPTS "  Scripts"
#define PANELS_STR_TREE_TEX "  Textures"

#define PANELS_STR_GRID_ROW1 "[DIR] Android        [DIR] iOS            [DIR] Metro"
#define PANELS_STR_GRID_ROW2 "[DIR] UnityAnalytics [DIR] WP8            [DLL] UnityEngine"
#define PANELS_STR_GRID_ROW3 "[DLL] Analytics.dll  [DLL] System.Core    [DLL] WebGL.dll"
#define PANELS_STR_PROJECT_STATUS "UnityEngine.Cloud.Analytics.dll                [---O---]"

#define PANELS_STR_LOG_INIT "[INFO] Unity Pro 2-by-3 Layout Active"
#define PANELS_STR_LOG_VIEW "[INFO] Viewport: 3D Perspective Ready"
#define PANELS_STR_LOG_ENT "[INFO] Scene: SAMPLE SCENE.unity loaded"
#define PANELS_STR_LOG_KEYS "[INFO] F1:Toggle Space:Play N:New Delete:Del"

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
