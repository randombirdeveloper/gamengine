#ifndef GAME_FPS_BINOCULARS_DEFS_H
#define GAME_FPS_BINOCULARS_DEFS_H

#include <stdbool.h>
#include <stdint.h>

#define FPS_BINOCULARS_PATH_MESH "@assets://models/fps_binoculars.mesh3d"

#define FPS_BINOCULARS_STATE_STOWED 0U
#define FPS_BINOCULARS_STATE_EQUIPPING 1U
#define FPS_BINOCULARS_STATE_ACTIVE 2U
#define FPS_BINOCULARS_STATE_STOWING 3U

#define FPS_BINOCULARS_MODE_WHITE_HOT 0U
#define FPS_BINOCULARS_MODE_BLACK_HOT 1U
#define FPS_BINOCULARS_MODE_GREEN_HOT 2U
#define FPS_BINOCULARS_MODE_RED_HOT 3U
#define FPS_BINOCULARS_MODE_IRON 4U
#define FPS_BINOCULARS_MODE_COUNT 5U

#define FPS_BINOCULARS_ZOOM_1X 1.0f
#define FPS_BINOCULARS_ZOOM_2X 2.0f
#define FPS_BINOCULARS_ZOOM_4X 4.0f
#define FPS_BINOCULARS_ZOOM_8X 8.0f
#define FPS_BINOCULARS_ZOOM_STEP_COUNT 4U

#define FPS_BINOCULARS_EQUIP_DURATION 0.35f
#define FPS_BINOCULARS_STOW_DURATION 0.30f
#define FPS_BINOCULARS_NUC_INTERVAL 45.0f
#define FPS_BINOCULARS_NUC_DURATION 0.25f

#define FPS_BINOCULARS_DEFAULT_TEMP 24.5f
#define FPS_BINOCULARS_DEFAULT_BATTERY 98.0f
#define FPS_BINOCULARS_BATTERY_DRAIN_PER_SEC 0.05f

#define FPS_BINOCULARS_F32_ZERO 0.0f
#define FPS_BINOCULARS_F32_ONE 1.0f
#define FPS_BINOCULARS_EPSILON 0.001f
#define FPS_BINOCULARS_U32_ONE 1U

typedef struct FpsBinoculars {
    uint32_t state;
    float transition_timer;
    float raise_blend;
    uint32_t thermal_mode;
    uint32_t zoom_step;
    float zoom_factor;
    float nuc_timer;
    bool is_nuc_active;
    float battery_level;
    float core_temp_c;
} FpsBinoculars;

#endif
