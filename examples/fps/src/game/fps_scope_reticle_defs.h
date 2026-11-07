#ifndef GAME_FPS_SCOPE_RETICLE_DEFS_H
#define GAME_FPS_SCOPE_RETICLE_DEFS_H

#include <stdint.h>
#include <stdbool.h>
#include "math/vec4.h"
#include "ui/ui_defs.h"

#define FPS_SCOPE_RETICLE_COLOR_HAIR ((Vec4){ 0.08f, 0.08f, 0.08f, 0.92f })
#define FPS_SCOPE_RETICLE_COLOR_POST ((Vec4){ 0.05f, 0.05f, 0.05f, 0.95f })
#define FPS_SCOPE_RETICLE_COLOR_DOT ((Vec4){ 0.95f, 0.18f, 0.18f, 0.95f })
#define FPS_SCOPE_RETICLE_COLOR_TICK ((Vec4){ 0.12f, 0.12f, 0.12f, 0.85f })

#define FPS_SCOPE_RETICLE_HAIR_THICK 1.0f
#define FPS_SCOPE_RETICLE_POST_THICK 3.0f
#define FPS_SCOPE_RETICLE_DOT_DIM 3.0f
#define FPS_SCOPE_RETICLE_DOT_HALF 1.5f
#define FPS_SCOPE_RETICLE_CENTER_GAP 8.0f
#define FPS_SCOPE_RETICLE_POST_RATIO 0.35f
#define FPS_SCOPE_RETICLE_TICK_LEN 6.0f
#define FPS_SCOPE_RETICLE_TICK_HALF 3.0f
#define FPS_SCOPE_RETICLE_TICK_OFFSET_1 25.0f
#define FPS_SCOPE_RETICLE_TICK_OFFSET_2 50.0f
#define FPS_SCOPE_RETICLE_TICK_OFFSET_3 75.0f
#define FPS_SCOPE_RETICLE_TICK_COUNT 3U

#define FPS_SCOPE_RETICLE_F32_ZERO 0.0f
#define FPS_SCOPE_RETICLE_F32_HALF 0.5f
#define FPS_SCOPE_RETICLE_F32_ONE 1.0f

typedef struct FpsScopeReticleDesc {
    UiRect lens_rect;
    float alpha;
    bool illuminated;
} FpsScopeReticleDesc;

#endif
