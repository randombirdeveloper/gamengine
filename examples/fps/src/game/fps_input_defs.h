#ifndef GAME_FPS_INPUT_DEFS_H
#define GAME_FPS_INPUT_DEFS_H

typedef enum FpsInputAction {
    FPS_INPUT_FORWARD,
    FPS_INPUT_BACK,
    FPS_INPUT_LEFT,
    FPS_INPUT_RIGHT,
    FPS_INPUT_SPRINT,
    FPS_INPUT_SPRINT_RIGHT,
    FPS_INPUT_JUMP,
    FPS_INPUT_FIRE,
    FPS_INPUT_RELOAD,
    FPS_INPUT_INTERACT,
    FPS_INPUT_CROUCH,
    FPS_INPUT_PRONE,
    FPS_INPUT_SLOT1,
    FPS_INPUT_SLOT2,
    FPS_INPUT_SLOT3,
    FPS_INPUT_SLOT4,
    FPS_INPUT_SLOT5,
    FPS_INPUT_SLOT6,
    FPS_INPUT_LOOK_LEFT,
    FPS_INPUT_LOOK_RIGHT,
    FPS_INPUT_LOOK_UP,
    FPS_INPUT_LOOK_DOWN,
    FPS_INPUT_PAUSE,
    FPS_INPUT_LOCALE,
    FPS_INPUT_RESTART,
    FPS_INPUT_THROW_GRENADE,
    FPS_INPUT_THROW_FLASH,
    FPS_INPUT_WEAPON_TRICK,
    FPS_INPUT_THROW_WEAPON,
    FPS_INPUT_THROW_ROCK,
    FPS_INPUT_AIM,
    FPS_INPUT_ZOOM_CYCLE,
    FPS_INPUT_HOLD_BREATH,
    FPS_INPUT_SHOP,
    FPS_INPUT_BINOCULARS,
    FPS_INPUT_BINOCULARS_MODE,
    FPS_INPUT_MAP_TOGGLE,
    FPS_INPUT_QUICK_SAVE,
    FPS_INPUT_THROW_SMOKE,
    FPS_INPUT_FLASHLIGHT,
    FPS_INPUT_ACTION_COUNT
} FpsInputAction;

#define FPS_INPUT_ACTION_NAMES {"fps_forward", "fps_back", "fps_left", "fps_right", "fps_sprint", "fps_sprint_right", "jump", "fire", "reload", "interact", "fps_crouch", "fps_prone", "fps_slot1", "fps_slot2", "fps_slot3", "fps_slot4", "fps_slot5", "fps_slot6", "fps_look_left", "fps_look_right", "fps_look_up", "fps_look_down", "pause", "fps_locale", "fps_restart", "fps_throw_grenade", "fps_throw_flash", "fps_weapon_trick", "fps_throw_weapon", "fps_throw_rock", "fps_aim", "fps_zoom_cycle", "fps_hold_breath", "fps_shop", "fps_binoculars", "fps_binoculars_mode", "fps_map_toggle", "fps_quick_save", "fps_throw_smoke", "fps_flashlight"}
#define FPS_INPUT_SETTINGS_URI "@config://fps_interactions.cfg"
#define FPS_INPUT_BINDINGS_URI "@config://input_bindings.cfg"
#define FPS_INPUT_SENSITIVITY_KEY "fps.input.mouse_sensitivity"
#define FPS_INPUT_TURN_KEY "fps.input.turn_speed_degrees"
#define FPS_INPUT_DISTANCE_KEY "fps.interaction.distance"
#define FPS_INPUT_MIN_SENSITIVITY (0.001)
#define FPS_INPUT_MAX_SENSITIVITY (10.0)
#define FPS_INPUT_MAX_TURN (360.0)
#define FPS_INPUT_MAX_DISTANCE (10.0)
#define FPS_INPUT_WHEEL_DEADZONE (0.05f)
#define FPS_INPUT_ZOOM_STEP_IN ((int32_t)1)
#define FPS_INPUT_ZOOM_STEP_OUT ((int32_t)-1)
#define FPS_INPUT_ZOOM_STEP_NONE ((int32_t)0)
#define FPS_ROOM_LOCALE_KEYS {"fps.room.r0", "fps.room.r1", "fps.room.r2", "fps.room.r3", "fps.room.r4", "fps.room.r5", "fps.room.r6", "fps.room.r7"}

#endif
