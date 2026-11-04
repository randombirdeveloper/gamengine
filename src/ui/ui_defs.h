#ifndef UI_UI_DEFS_H
#define UI_UI_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/string_intern.h"
#include "i18n/i18n_defs.h"
#include "math/math_defs.h"
#include "math/vec2.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_types.h"

#define UI_MAX_WIDGETS 128U
#define UI_MAX_CHILDREN 16U
#define UI_MAX_TEXT_QUADS 2048U
#define UI_MAX_BATCH_QUADS 2048U
#define UI_MAX_QUAD_INDEX_LIMIT 16384U
#define UI_MAX_PARAM_COUNT 4U
#define UI_MAX_FORMATTED_BYTES 256U
#define UI_MAX_DIRECT_TEXT_LEN 128U
#define UI_WIDGET_INVALID_INDEX 0xFFFFFFFFU

#define UI_DEFAULT_SCREEN_W 1280.0f
#define UI_DEFAULT_SCREEN_H 720.0f
#define UI_DEFAULT_FONT_SIZE 16.0f

#define UI_NEWLINE_CODEPOINT 10U
#define UI_SPACE_CODEPOINT 32U
#define UI_CHAR_NULL '\0'

#define UI_FLOAT_ZERO 0.0f
#define UI_FLOAT_ONE 1.0f
#define UI_FLOAT_HALF 0.5f
#define UI_FLOAT_TWO 2.0f

#define UI_U32_ZERO 0U
#define UI_U32_ONE 1U
#define UI_U32_TWO 2U
#define UI_U32_THREE 3U
#define UI_U32_FOUR 4U
#define UI_U32_SIX 6U
#define UI_U32_EIGHT 8U
#define UI_U32_NINE 9U

#define UI_ALIGN_VERTEX 16U
#define UI_ALIGN_INDEX 16U
#define UI_ALIGN_DEFAULT 16U

#define UI_INDICES_PER_QUAD 6U
#define UI_VERTICES_PER_QUAD 4U

#define UI_INDEX_0 0U
#define UI_INDEX_1 1U
#define UI_INDEX_2 2U
#define UI_INDEX_3 3U
#define UI_INDEX_4 4U
#define UI_INDEX_5 5U

#define UI_CORNER_0 0U
#define UI_CORNER_1 1U
#define UI_CORNER_2 2U
#define UI_CORNER_3 3U

#define UI_PASS_QUEUE_CAP 512U
#define UI_RENDER_LAYER 240U

typedef enum UiWidgetType {
    UI_WIDGET_TYPE_CONTAINER = 0,
    UI_WIDGET_TYPE_PANEL = 1,
    UI_WIDGET_TYPE_TEXT = 2,
    UI_WIDGET_TYPE_BUTTON = 3,
    UI_WIDGET_TYPE_IMAGE = 4
} UiWidgetType;

typedef enum UiLayoutDirection {
    UI_LAYOUT_DIR_NONE = 0,
    UI_LAYOUT_DIR_HORIZONTAL = 1,
    UI_LAYOUT_DIR_VERTICAL = 2
} UiLayoutDirection;

typedef enum UiTextAlign {
    UI_TEXT_ALIGN_LEFT = 0,
    UI_TEXT_ALIGN_CENTER = 1,
    UI_TEXT_ALIGN_RIGHT = 2
} UiTextAlign;

typedef enum UiDirtyReason {
    UI_DIRTY_NONE = 0U,
    UI_DIRTY_CONTENT = 1U << 0,
    UI_DIRTY_FONT = 1U << 1,
    UI_DIRTY_SCALE = 1U << 2,
    UI_DIRTY_LOCALE = 1U << 3,
    UI_DIRTY_BINDING = 1U << 4,
    UI_DIRTY_LAYOUT = 1U << 5
} UiDirtyReason;

typedef struct UiRect {
    float x;
    float y;
    float width;
    float height;
} UiRect;

typedef struct UiMargins {
    float left;
    float right;
    float top;
    float bottom;
} UiMargins;

typedef struct UiNineSlice {
    float left;
    float right;
    float top;
    float bottom;
} UiNineSlice;

typedef struct UiTransform {
    Vec2 anchor_min;
    Vec2 anchor_max;
    Vec2 pivot;
    UiRect rect;
    UiLayoutDirection layout_dir;
    float spacing;
    UiMargins padding;
} UiTransform;

typedef struct UiVertex {
    Vec2 position;
    Vec2 uv;
    Vec4 color;
} UiVertex;

#endif
