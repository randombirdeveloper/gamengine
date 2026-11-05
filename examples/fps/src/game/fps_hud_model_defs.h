#ifndef GAME_FPS_HUD_MODEL_DEFS_H
#define GAME_FPS_HUD_MODEL_DEFS_H

#include "game/fps_defs.h"

#define FPS_HUD_MODEL_MAX_BARS FPS_MONSTER_MAX_COUNT
#define FPS_HUD_HEAD_ANCHOR_OFFSET ((float)1.8f)
#define FPS_HUD_BAR_MAX_DISTANCE ((float)35.0f)
#define FPS_HUD_BAR_MIN_DISTANCE ((float)0.5f)
#define FPS_HUD_BAR_MIN_WIDTH ((float)24.0f)
#define FPS_HUD_BAR_MAX_WIDTH ((float)80.0f)
#define FPS_HUD_BAR_HEIGHT ((float)6.0f)
#define FPS_HUD_BAR_DIST_SCALE ((float)350.0f)
#define FPS_HUD_BAR_DIST_COEFF ((float)0.12f)
#define FPS_HUD_BAR_DIST_BASE ((float)1.0f)
#define FPS_HUD_HIT_MARKER_DURATION ((float)0.22f)
#define FPS_HUD_LOS_CLEARANCE_EPSILON ((float)0.15f)
#define FPS_HUD_BAR_STACK_GAP ((float)2.0f)
#define FPS_HUD_BAR_OVERLAP_X_THRESH ((float)0.7f)
#define FPS_HUD_BAR_OVERLAP_Y_THRESH ((float)2.0f)
#define FPS_HUD_TRAIL_DECAY_RATE ((float)3.33f)

#define FPS_HUD_COLOR_BAR_BG ((uint32_t)0xFF202020U)
#define FPS_HUD_COLOR_BAR_BORDER ((uint32_t)0xFF0A0A0AU)
#define FPS_HUD_COLOR_BAR_FILL_ENEMY ((uint32_t)0xFFCC2222U)
#define FPS_HUD_COLOR_BAR_FILL_TARGET ((uint32_t)0xFFE0A020U)
#define FPS_HUD_COLOR_BAR_TRAIL ((uint32_t)0xFFE08020U)

#endif