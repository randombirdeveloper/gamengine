#ifndef RENDERER_PASSES_2D_DEBUG_2D_PASS_DEFS_H
#define RENDERER_PASSES_2D_DEBUG_2D_PASS_DEFS_H

#include <stdint.h>
#include "math/vec3.h"
#include "math/vec4.h"

#define DEBUG_2D_MAX_LINES 4096U
#define DEBUG_2D_MAX_VERTICES (DEBUG_2D_MAX_LINES * 2U)
#define DEBUG_2D_VERTICES_PER_LINE 2U
#define DEBUG_2D_CIRCLE_SEGMENTS 16U
#define DEBUG_2D_AABB_LINE_COUNT 4U
#define DEBUG_2D_ALIGN_VERTEX 16U

#define DEBUG_2D_U32_ZERO 0U
#define DEBUG_2D_U32_ONE 1U
#define DEBUG_2D_U32_TWO 2U
#define DEBUG_2D_U32_FOUR 4U

#define DEBUG_2D_FLOAT_ZERO 0.0f
#define DEBUG_2D_FLOAT_ONE 1.0f
#define DEBUG_2D_TWO_PI 6.28318530717958647692f

#define DEBUG_2D_RENDER_LAYER 230U

typedef struct DebugVertex2D {
    Vec3 position;
    Vec4 color;
} DebugVertex2D;

#endif
