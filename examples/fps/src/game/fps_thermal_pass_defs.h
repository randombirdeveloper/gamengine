#ifndef GAME_FPS_THERMAL_PASS_DEFS_H
#define GAME_FPS_THERMAL_PASS_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_binoculars_defs.h"
#include "math/vec2.h"
#include "math/vec4.h"
#include "ui/ui_defs.h"

#define FPS_THERMAL_COLOR_BG_WHITE_HOT ((Vec4){ 0.05f, 0.08f, 0.12f, 0.94f })
#define FPS_THERMAL_COLOR_BG_BLACK_HOT ((Vec4){ 0.88f, 0.90f, 0.92f, 0.94f })
#define FPS_THERMAL_COLOR_HEAT_WHITE ((Vec4){ 0.98f, 0.98f, 0.92f, 0.95f })
#define FPS_THERMAL_COLOR_HEAT_BLACK ((Vec4){ 0.02f, 0.02f, 0.04f, 0.95f })
#define FPS_THERMAL_COLOR_HUD_TEXT ((Vec4){ 0.18f, 0.92f, 0.55f, 0.92f })
#define FPS_THERMAL_COLOR_MASK ((Vec4){ 0.0f, 0.0f, 0.0f, 0.98f })

#define FPS_THERMAL_RETICLE_THICK 1.0f
#define FPS_THERMAL_RETICLE_LEN 24.0f
#define FPS_THERMAL_RETICLE_GAP 10.0f
#define FPS_THERMAL_LENS_RATIO 0.88f
#define FPS_THERMAL_MIN_DIM 10.0f
#define FPS_THERMAL_OPACITY_MULT 0.72f
#define FPS_THERMAL_MASK_X_RATIO 0.12f
#define FPS_THERMAL_MASK_Y_RATIO 0.10f
#define FPS_THERMAL_CARD_W 70.0f
#define FPS_THERMAL_CARD_H 16.0f
#define FPS_THERMAL_CARD_Y_RATIO 0.15f
#define FPS_THERMAL_LABEL_HEIGHT (24.0f)
#define FPS_THERMAL_STATUS_Y_RATIO (0.84f)
#define FPS_THERMAL_STATUS_CAPACITY (64U)
#define FPS_THERMAL_STATUS_FORMAT "%.0fx     %.0f%%"
#define FPS_THERMAL_MODE_KEYS {"fps.optics.white_hot", "fps.optics.black_hot", "fps.optics.green_hot", "fps.optics.red_hot", "fps.optics.iron"}

#define FPS_THERMAL_F32_ZERO 0.0f
#define FPS_THERMAL_F32_HALF 0.5f
#define FPS_THERMAL_F32_ONE 1.0f
#define FPS_THERMAL_F32_TWO 2.0f

typedef struct FpsThermalTelemetry {
    float zoom_x;
    float temp_c;
    uint32_t mode;
    float battery_pct;
    float yaw_degrees;
} FpsThermalTelemetry;

#endif
