#ifndef GAME_FPS_AIM_DEFS_H
#define GAME_FPS_AIM_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FPS_AIM_STAGE_MAX_COUNT ((uint32_t)4U)
#define FPS_AIM_STAGE_MIN_COUNT ((uint32_t)1U)
#define FPS_AIM_BLEND_MIN (0.0f)
#define FPS_AIM_BLEND_MAX (1.0f)
#define FPS_AIM_AIMED_THRESHOLD (0.85f)
#define FPS_AIM_DEFAULT_BLEND_SECONDS (0.22f)
#define FPS_AIM_DEFAULT_STAGE_BLEND_SECONDS (0.15f)
#define FPS_AIM_DEFAULT_WHEEL_DEADZONE (0.10f)
#define FPS_AIM_DEFAULT_SENSITIVITY_SCALE (1.0f)
#define FPS_AIM_SETTINGS_URI "@config://fps_aim.cfg"

#define FPS_AIM_KEY_MODE "fps.aim.mode"
#define FPS_AIM_KEY_WHEEL_DEADZONE "fps.aim.wheel_deadzone"
#define FPS_AIM_KEY_STAGE_BLEND "fps.aim.stage_blend_seconds"
#define FPS_AIM_KEY_SENS_SCALE "fps.aim.look_sensitivity_scale"

#define FPS_AIM_MODE_STR_HOLD "hold"
#define FPS_AIM_MODE_STR_TOGGLE "toggle"

#define FPS_AIM_U32_ZERO ((uint32_t)0U)
#define FPS_AIM_U32_ONE ((uint32_t)1U)
#define FPS_AIM_I32_ZERO ((int32_t)0)
#define FPS_AIM_I32_ONE ((int32_t)1)

#define FPS_AIM_EPSILON_TIME (0.001f)
#define FPS_AIM_MIN_WHEEL_DEADZONE (0.01f)
#define FPS_AIM_MAX_WHEEL_DEADZONE (1.0f)
#define FPS_AIM_MIN_STAGE_BLEND (0.01f)
#define FPS_AIM_MAX_STAGE_BLEND (2.0f)
#define FPS_AIM_MIN_SENSITIVITY_SCALE (0.01f)
#define FPS_AIM_MAX_SENSITIVITY_SCALE (10.0f)

#define FPS_AIM_MIN_STAGE_MAG (1.0f)
#define FPS_AIM_MAX_STAGE_MAG (50.0f)
#define FPS_AIM_MIN_BLEND_SECONDS (0.01f)
#define FPS_AIM_MAX_BLEND_SECONDS (2.0f)
#define FPS_AIM_MIN_SCOPE_SENS (0.01f)
#define FPS_AIM_MAX_SCOPE_SENS (5.0f)
#define FPS_AIM_MIN_KICK_SCALE (0.0f)
#define FPS_AIM_MAX_KICK_SCALE (2.0f)
#define FPS_AIM_MIN_MOVE_SCALE (0.01f)
#define FPS_AIM_MAX_MOVE_SCALE (1.5f)
#define FPS_AIM_MIN_SPREAD_SCALE (0.0f)
#define FPS_AIM_MAX_SPREAD_SCALE (1.5f)
#define FPS_AIM_MIN_MOVE_SPREAD_DEG (0.0f)
#define FPS_AIM_MAX_MOVE_SPREAD_DEG (45.0f)

#define FPS_AIM_SCOPE_AK47_MAG (1.35f)
#define FPS_AIM_SCOPE_P90_MAG (1.60f)
#define FPS_AIM_SCOPE_GLOCK_MAG (1.20f)
#define FPS_AIM_SCOPE_SNIPER_MAG_1 (4.00f)
#define FPS_AIM_SCOPE_SNIPER_MAG_2 (8.00f)

#define FPS_AIM_SCOPE_AK47_BLEND (0.22f)
#define FPS_AIM_SCOPE_P90_BLEND (0.20f)
#define FPS_AIM_SCOPE_GLOCK_BLEND (0.18f)
#define FPS_AIM_SCOPE_SNIPER_BLEND (0.28f)

#define FPS_AIM_SCOPE_AK47_KICK (0.70f)
#define FPS_AIM_SCOPE_P90_KICK (0.70f)
#define FPS_AIM_SCOPE_GLOCK_KICK (0.80f)
#define FPS_AIM_SCOPE_SNIPER_KICK (0.40f)

#define FPS_AIM_SCOPE_AK47_MOVE (0.80f)
#define FPS_AIM_SCOPE_P90_MOVE (0.85f)
#define FPS_AIM_SCOPE_GLOCK_MOVE (0.90f)
#define FPS_AIM_SCOPE_SNIPER_MOVE (0.50f)

#define FPS_AIM_SCOPE_BOB_DEFAULT (0.20f)
#define FPS_AIM_SCOPE_BOB_SNIPER (0.05f)

#define FPS_AIM_SCOPE_SPREAD_DEFAULT (0.50f)
#define FPS_AIM_SCOPE_SPREAD_SNIPER (0.10f)

#define FPS_AIM_SCOPE_MOVE_SPREAD_AK47 (1.00f)
#define FPS_AIM_SCOPE_MOVE_SPREAD_P90 (1.00f)
#define FPS_AIM_SCOPE_MOVE_SPREAD_GLOCK (0.50f)
#define FPS_AIM_SCOPE_MOVE_SPREAD_SNIPER (4.00f)

typedef enum FpsAimPhase {
    FPS_AIM_PHASE_IDLE = 0,
    FPS_AIM_PHASE_ENTERING = 1,
    FPS_AIM_PHASE_AIMED = 2,
    FPS_AIM_PHASE_EXITING = 3
} FpsAimPhase;

typedef enum FpsAimMode {
    FPS_AIM_MODE_HOLD = 0,
    FPS_AIM_MODE_TOGGLE = 1
} FpsAimMode;

typedef struct FpsAimWeaponScope {
    bool enabled;
    bool overlay;
    uint32_t stage_count;
    float stages[FPS_AIM_STAGE_MAX_COUNT];
    float blend_seconds;
    float stage_blend_seconds;
    float scope_sensitivity;
    float kick_scale;
    float move_scale;
    float bob_scale;
    float spread_scale;
    float move_spread_degrees;
    bool exit_on_reload;
    bool allow_airborne;
} FpsAimWeaponScope;

typedef struct FpsAimInput {
    bool aim_held;
    bool aim_pressed;
    int32_t zoom_step;
    bool zoom_cycle;
    bool hold_breath;
} FpsAimInput;

typedef struct FpsAimState {
    FpsAimPhase phase;
    float blend;
    float blend_previous;
    uint32_t zoom_stage;
    float current_stage_blend;
    bool toggle_latched;
    uint32_t weapon_type_latched;
} FpsAimState;

typedef struct FpsAimSettings {
    FpsAimMode mode;
    float wheel_deadzone;
    float stage_blend_seconds;
    float look_sensitivity_scale;
} FpsAimSettings;

#endif
