#ifndef EDITOR_EDITOR_DEFS_H
#define EDITOR_EDITOR_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "ui/ui_defs.h"

#define EDITOR_U32_ZERO 0U
#define EDITOR_U32_ONE 1U
#define EDITOR_U32_TWO 2U
#define EDITOR_U32_THREE 3U
#define EDITOR_U32_FOUR 4U
#define EDITOR_U32_FIVE 5U
#define EDITOR_U32_SIX 6U

#define EDITOR_F32_ZERO 0.0f
#define EDITOR_F32_ONE 1.0f
#define EDITOR_F32_HALF 0.5f

#define EDITOR_DEFAULT_LEFT_RATIO 0.20f
#define EDITOR_DEFAULT_RIGHT_RATIO 0.25f
#define EDITOR_DEFAULT_BOTTOM_RATIO 0.25f

#define EDITOR_PANEL_MAX_COUNT 16U
#define EDITOR_PANEL_NAME_MAX_LEN 32U
#define EDITOR_HISTORY_MAX_COMMANDS 64U
#define EDITOR_COMMAND_PAYLOAD_MAX_BYTES 64U

typedef enum EditorMode {
    EDITOR_MODE_2D = 0,
    EDITOR_MODE_3D = 1,
    EDITOR_MODE_PLAY = 2,
    EDITOR_MODE_PAUSE = 3,
    EDITOR_MODE_STEP = 4
} EditorMode;

typedef enum EditorTool {
    EDITOR_TOOL_SELECT = 0,
    EDITOR_TOOL_TRANSLATE = 1,
    EDITOR_TOOL_ROTATE = 2,
    EDITOR_TOOL_SCALE = 3
} EditorTool;

typedef enum EditorDockSlot {
    EDITOR_DOCK_SLOT_CENTER = 0,
    EDITOR_DOCK_SLOT_LEFT = 1,
    EDITOR_DOCK_SLOT_RIGHT = 2,
    EDITOR_DOCK_SLOT_BOTTOM = 3,
    EDITOR_DOCK_SLOT_FLOAT = 4
} EditorDockSlot;

typedef enum EditorPanelId {
    EDITOR_PANEL_ID_VIEWPORT = 0,
    EDITOR_PANEL_ID_HIERARCHY = 1,
    EDITOR_PANEL_ID_INSPECTOR = 2,
    EDITOR_PANEL_ID_ASSETS = 3,
    EDITOR_PANEL_ID_CONSOLE = 4,
    EDITOR_PANEL_ID_BLUEPRINT = 5
} EditorPanelId;

#endif
