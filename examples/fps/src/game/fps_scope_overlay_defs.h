#ifndef GAME_FPS_SCOPE_OVERLAY_DEFS_H
#define GAME_FPS_SCOPE_OVERLAY_DEFS_H

#include <stdint.h>
#include <stdbool.h>
#include "math/vec2.h"

#define FPS_SCOPE_LENS_RATIO_DEFAULT (0.92f)
#define FPS_SCOPE_BLEND_MIN (0.85f)
#define FPS_SCOPE_BLEND_MAX (1.00f)
#define FPS_SCOPE_VIEWMODEL_HIDE_BLEND (0.90f)

#define FPS_SCOPE_BLACK_RECT_COUNT (4U)
#define FPS_SCOPE_RECT_LEFT (0U)
#define FPS_SCOPE_RECT_RIGHT (1U)
#define FPS_SCOPE_RECT_TOP (2U)
#define FPS_SCOPE_RECT_BOTTOM (3U)

#define FPS_SCOPE_SMOOTH_FACTOR_3 (3.0f)
#define FPS_SCOPE_SMOOTH_FACTOR_2 (2.0f)
#define FPS_SCOPE_HALF (0.5f)

#define FPS_SCOPE_ALPHA_AK47 (0.6f)
#define FPS_SCOPE_ALPHA_P90 (0.6f)
#define FPS_SCOPE_ALPHA_GLOCK (0.7f)
#define FPS_SCOPE_ALPHA_SNIPER (0.0f)
#define FPS_SCOPE_ALPHA_DEFAULT (1.0f)

typedef struct FpsScopeRect {
    float x;
    float y;
    float width;
    float height;
} FpsScopeRect;

typedef struct FpsScopeGeometry {
    bool active;
    float alpha;
    bool hide_viewmodel;
    FpsScopeRect lens_rect;
    FpsScopeRect black_rects[FPS_SCOPE_BLACK_RECT_COUNT];
} FpsScopeGeometry;

#endif
