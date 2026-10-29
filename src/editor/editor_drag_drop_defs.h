#ifndef EDITOR_EDITOR_DRAG_DROP_DEFS_H
#define EDITOR_EDITOR_DRAG_DROP_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define DRAG_DROP_LABEL_MAX_LEN ((size_t)32U)
#define DRAG_DROP_ZERO_SZ ((size_t)0U)
#define DRAG_DROP_ONE_SZ ((size_t)1U)

#define DRAG_INT_ZERO ((int32_t)0)
#define DRAG_INT_ONE ((int32_t)1)
#define DRAG_INT_TWO ((int32_t)2)
#define DRAG_INT_FOUR ((int32_t)4)
#define DRAG_INT_SIX ((int32_t)6)
#define DRAG_INT_EIGHT ((int32_t)8)
#define DRAG_INT_TEN ((int32_t)10)
#define DRAG_INT_SIXTEEN ((int32_t)16)
#define DRAG_INT_TWENTY ((int32_t)20)

#define DRAG_F32_ZERO (0.0f)
#define DRAG_F32_DEFAULT_THRESHOLD (4.0f)
#define DRAG_CHAR_NULL ((char)'\0')
#define DRAG_FONT_SCALE ((uint32_t)1U)

#define DRAG_BADGE_WIDTH ((int32_t)110)
#define DRAG_BADGE_HEIGHT ((int32_t)22)
#define DRAG_BADGE_OFFSET_X ((int32_t)12)
#define DRAG_BADGE_OFFSET_Y ((int32_t)12)

#define DRAG_COLOR_BADGE_BG ((uint32_t)0x2D2D30U)
#define DRAG_COLOR_BADGE_BORDER ((uint32_t)0x007ACDU)
#define DRAG_COLOR_BADGE_TEXT ((uint32_t)0xFFFFFFU)
#define DRAG_COLOR_ICON_PLUS ((uint32_t)0x2ECC71U)
#define DRAG_COLOR_TARGET_HL ((uint32_t)0x3E3E42U)

#define DRAG_PREFIX_ASSET "[Asset] "
#define DRAG_PREFIX_ENTITY "[Entity] "
#define DRAG_PREFIX_PRESET "[Preset] "
#define DRAG_PREFIX_DEFAULT "[Drag] "
#define DRAG_ICON_PLUS "+"

typedef enum EditorDragDropType {
    DRAG_DROP_TYPE_NONE = 0,
    DRAG_DROP_TYPE_ASSET = 1,
    DRAG_DROP_TYPE_HIERARCHY = 2,
    DRAG_DROP_TYPE_PALETTE = 3,
    DRAG_DROP_TYPE_ENTITY = 4
} EditorDragDropType;

typedef enum EditorDropTarget {
    DROP_TARGET_NONE = 0,
    DROP_TARGET_VIEWPORT = 1,
    DROP_TARGET_HIERARCHY = 2,
    DROP_TARGET_INSPECTOR = 3
} EditorDropTarget;

#endif
