#ifndef GAME_FPS_SCOPE_SWAY_DEFS_H
#define GAME_FPS_SCOPE_SWAY_DEFS_H

#include <stdint.h>
#include <stdbool.h>
#include "math/vec2.h"

#define FPS_SWAY_SNIPER_BASE_DEG (0.30f)
#define FPS_SWAY_STANCE_STAND (1.0f)
#define FPS_SWAY_STANCE_CROUCH (0.5f)
#define FPS_SWAY_STANCE_PRONE (0.2f)
#define FPS_SWAY_MOVE_MULT (3.0f)
#define FPS_SWAY_BREATH_HOLD_MULT (0.1f)
#define FPS_SWAY_EXHALE_PENALTY_MULT (1.6f)

#define FPS_SWAY_BREATH_CAPACITY_SEC (3.0f)
#define FPS_SWAY_EXHALE_PENALTY_SEC (1.2f)
#define FPS_SWAY_MIN_RESUME_FRACTION (0.35f)
#define FPS_SWAY_RECOVER_SCALE (1.5f)

#define FPS_SWAY_FREQ_YAW (1.75f)
#define FPS_SWAY_FREQ_PITCH (2.45f)
#define FPS_SWAY_PHASE_PITCH (1.23f)

typedef enum FpsBreathState {
    FPS_BREATH_STATE_IDLE,
    FPS_BREATH_STATE_HOLDING,
    FPS_BREATH_STATE_EXHAUSTED,
    FPS_BREATH_STATE_RECOVERING
} FpsBreathState;

typedef struct FpsScopeSwayState {
    float breath_time;
    float penalty_timer;
    FpsBreathState breath_state;
    Vec2 last_sway_degrees;
} FpsScopeSwayState;

typedef struct FpsScopeSwayInput {
    bool aim_active;
    bool breath_enabled;
    bool hold_breath_down;
    uint32_t stance;
    bool is_moving;
    float blend;
    float base_sway_degrees;
    float elapsed_seconds;
    float delta_time;
} FpsScopeSwayInput;

typedef struct FpsScopeSwayOutput {
    Vec2 sway_degrees;
    float breath_fraction;
    FpsBreathState breath_state;
    bool event_breath_in;
    bool event_breath_out;
} FpsScopeSwayOutput;

#endif
