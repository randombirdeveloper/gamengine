#ifndef GAME_FPS_INTERACTION_FOCUS_DEFS_H
#define GAME_FPS_INTERACTION_FOCUS_DEFS_H

#include "game/fps_defs.h"
#include "game/fps_scene_bindings_defs.h"

#define FPS_INTERACT_KEY_CAP 32U
#define FPS_INTERACT_ACTION_CAP 64U
#define FPS_INTERACT_TOOLTIP_CAP 128U

#define FPS_INTERACT_DEFAULT_DISTANCE ((float)3.0f)
#define FPS_INTERACT_DEFAULT_CONE_DEG ((float)25.0f)
#define FPS_INTERACT_DEFAULT_HYSTERESIS ((float)0.18f)
#define FPS_INTERACT_DEFAULT_LINGER_SEC ((float)0.08f)
#define FPS_INTERACT_ANGLE_WEIGHT ((float)2.2f)
#define FPS_INTERACT_TIE_EPSILON ((float)0.02f)
#define FPS_INTERACT_LOS_EPSILON ((float)0.12f)
#define FPS_INTERACT_DOOR_CENTER_Y ((float)1.4f)
#define FPS_INTERACT_DOOR_HALF_H ((float)1.4f)
#define FPS_INTERACT_DOOR_HALF_T ((float)0.35f)
#define FPS_INTERACT_TARGET_HEIGHT ((float)1.7f)
#define FPS_INTERACT_TARGET_HALF_W ((float)0.45f)

#define FPS_INTERACT_CFG_CONE_KEY "fps.interaction.cone_half_angle_degrees"
#define FPS_INTERACT_CFG_HYST_KEY "fps.interaction.hysteresis_margin"
#define FPS_INTERACT_CFG_LINGER_KEY "fps.interaction.linger_seconds"
#define FPS_INTERACT_MIN_CONE_DEG (5.0)
#define FPS_INTERACT_MAX_CONE_DEG (85.0)
#define FPS_INTERACT_MAX_HYSTERESIS (2.0)
#define FPS_INTERACT_MAX_LINGER (1.0)

#define FPS_INTERACT_ACTION_NAME "interact"
#define FPS_INTERACT_DEFAULT_KEY_LABEL "E"
#define FPS_INTERACT_EMPTY_STR ""
#define FPS_INTERACT_CHAR_UPPER_A 'A'
#define FPS_INTERACT_TOKEN_KEY "{key}"
#define FPS_INTERACT_TOKEN_ACTION "{action}"
#define FPS_INTERACT_TOKEN_KEY_LEN 5U
#define FPS_INTERACT_TOKEN_ACTION_LEN 8U

#define FPS_LOCALE_KEY_INTERACT_TEMPLATE "fps.interact.prompt_template"
#define FPS_LOCALE_KEY_INTERACT_LOCKED_TPL "fps.interact.locked_template"
#define FPS_LOCALE_KEY_ACT_DOOR_OPEN "fps.interact.door_open"
#define FPS_LOCALE_KEY_ACT_DOOR_CLOSE "fps.interact.door_close"
#define FPS_LOCALE_KEY_ACT_DOOR_LOCKED "fps.interact.door_locked"
#define FPS_LOCALE_KEY_ACT_FRIDGE_OPEN "fps.interact.fridge_open"
#define FPS_LOCALE_KEY_ACT_FRIDGE_CLOSE "fps.interact.fridge_close"
#define FPS_LOCALE_KEY_ACT_GURNEY_LIE "fps.interact.gurney_lie"
#define FPS_LOCALE_KEY_ACT_GURNEY_STAND "fps.interact.gurney_stand"
#define FPS_LOCALE_KEY_ACT_GURNEY_BLOCKED "fps.interact.gurney_exit_blocked"
#define FPS_LOCALE_KEY_ACT_TARGET_RESET "fps.interact.target_reset"
#define FPS_LOCALE_KEY_ACT_WEAPON_PICKUP "fps.interact.weapon_pickup"
#define FPS_LOCALE_KEY_ACT_AMMO_PICKUP "fps.interact.ammo_pickup"
#define FPS_LOCALE_KEY_ACT_AMMO_FULL "fps.interact.ammo_full"
#define FPS_LOCALE_KEY_ACT_ROCK_PICKUP "fps.interact.rock_pickup"

#define FPS_INTERACT_DEFAULT_TEMPLATE "[{key}] {action}"

typedef enum FpsFocusTargetKind {
    FPS_FOCUS_TARGET_NONE = 0,
    FPS_FOCUS_TARGET_DOOR = 1,
    FPS_FOCUS_TARGET_FRIDGE = 2,
    FPS_FOCUS_TARGET_GURNEY = 3,
    FPS_FOCUS_TARGET_TRAINING_TARGET = 4,
    FPS_FOCUS_TARGET_WEAPON_PICKUP = 5,
    FPS_FOCUS_TARGET_COUNT = 6
} FpsFocusTargetKind;

typedef enum FpsInteractActionKind {
    FPS_INTERACT_ACTION_NONE = 0,
    FPS_INTERACT_ACTION_DOOR_OPEN = 1,
    FPS_INTERACT_ACTION_DOOR_CLOSE = 2,
    FPS_INTERACT_ACTION_DOOR_LOCKED = 3,
    FPS_INTERACT_ACTION_FRIDGE_OPEN = 4,
    FPS_INTERACT_ACTION_FRIDGE_CLOSE = 5,
    FPS_INTERACT_ACTION_GURNEY_LIE = 6,
    FPS_INTERACT_ACTION_GURNEY_STAND = 7,
    FPS_INTERACT_ACTION_TARGET_RESET = 8,
    FPS_INTERACT_ACTION_GURNEY_BLOCKED = 9,
    FPS_INTERACT_ACTION_WEAPON_PICKUP = 10,
    FPS_INTERACT_ACTION_AMMO_PICKUP = 11,
    FPS_INTERACT_ACTION_AMMO_FULL = 12,
    FPS_INTERACT_ACTION_ROCK_PICKUP = 13,
    FPS_INTERACT_ACTION_COUNT = 14
} FpsInteractActionKind;

typedef enum FpsInteractReasonCode {
    FPS_INTERACT_REASON_NONE = 0,
    FPS_INTERACT_REASON_OK = 1,
    FPS_INTERACT_REASON_LOCKED = 2,
    FPS_INTERACT_REASON_OUT_OF_REACH = 3,
    FPS_INTERACT_REASON_OCCLUDED = 4,
    FPS_INTERACT_REASON_BUSY = 5,
    FPS_INTERACT_REASON_OCCUPIED = 6,
    FPS_INTERACT_REASON_STALE = 7,
    FPS_INTERACT_REASON_EXIT_BLOCKED = 8
} FpsInteractReasonCode;

#endif
