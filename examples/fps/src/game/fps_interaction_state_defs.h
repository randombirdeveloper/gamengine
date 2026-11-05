#ifndef GAME_FPS_INTERACTION_STATE_DEFS_H
#define GAME_FPS_INTERACTION_STATE_DEFS_H

#include "game/fps_interaction_focus_defs.h"

#define FPS_INTERACT_HAND_DURATION_DEFAULT ((float)0.25f)
#define FPS_INTERACT_GURNEY_EYE_OFFSET_Y ((float)0.85f)
#define FPS_INTERACT_GURNEY_EXIT_STEP_X ((float)1.15f)

typedef enum FpsHandActionKind {
    FPS_HAND_ACTION_NONE = 0,
    FPS_HAND_ACTION_RELOAD = 1,
    FPS_HAND_ACTION_MELEE = 2,
    FPS_HAND_ACTION_INTERACT = 3,
    FPS_HAND_ACTION_GURNEY = 4,
    FPS_HAND_ACTION_COUNT = 5
} FpsHandActionKind;

#endif
