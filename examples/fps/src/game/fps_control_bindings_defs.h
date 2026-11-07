#ifndef GAME_FPS_CONTROL_BINDINGS_DEFS_H
#define GAME_FPS_CONTROL_BINDINGS_DEFS_H

#define FPS_CONTROLS_USER_URI "@user://input_bindings.cfg"
#define FPS_CONTROLS_DEFAULT_URI "@config://input_bindings.cfg"
#define FPS_CONTROLS_SECTION "[actions]\n"
#define FPS_CONTROLS_ENTRY_FMT "%s = \"%s%s\"\n"
#define FPS_CONTROLS_KEY_FMT "actions.%s"
#define FPS_CONTROLS_BUFFER_CAP 4096U
#define FPS_CONTROLS_SPEC_CAP 64U
#define FPS_CONTROLS_KEY_CAP 64U
#define FPS_CONTROLS_PAGE_SIZE 8U
#define FPS_CONTROLS_FIRST_KEY 1U
#define FPS_CONTROLS_FIRST_MOUSE 1U
#define FPS_CONTROLS_MOUSE_LEFT "left"
#define FPS_CONTROLS_MOUSE_MIDDLE "middle"
#define FPS_CONTROLS_MOUSE_RIGHT "right"
#define FPS_CONTROLS_MOUSE_X1 "x1"
#define FPS_CONTROLS_MOUSE_X2 "x2"
#define FPS_CONTROLS_UNKNOWN "unknown"
#define FPS_CONTROLS_ACTION_NAMES FPS_INPUT_ACTION_NAMES
#define FPS_CONTROLS_LABEL_KEYS { \
    "fps.ui.act_forward", "fps.ui.act_back", "fps.ui.act_left", "fps.ui.act_right", \
    "fps.ui.act_sprint", "fps.ui.act_sprint_alt", "fps.ui.act_jump", "fps.ui.act_fire", \
    "fps.ui.act_reload", "fps.ui.act_interact", "fps.ui.act_crouch", "fps.ui.act_prone", \
    "fps.ui.act_slot1", "fps.ui.act_slot2", "fps.ui.act_slot3", "fps.ui.act_slot4", \
    "fps.ui.act_slot5", "fps.ui.act_slot6", "fps.ui.act_look_left", "fps.ui.act_look_right", \
    "fps.ui.act_look_up", "fps.ui.act_look_down", "fps.ui.act_pause", "fps.ui.act_lang", \
    "fps.ui.act_restart", "fps.ui.act_grenade", "fps.ui.act_flash", "fps.ui.act_trick", \
    "fps.ui.act_throw_weapon", "fps.ui.act_throw_cube", "fps.ui.act_aim", \
    "fps.ui.act_zoom", "fps.ui.act_breath", \
    "fps.ui.act_shop", "fps.ui.act_binoculars", "fps.ui.act_binoculars_mode", \
    "fps.ui.act_map", "fps.ui.act_quick_save", "fps.ui.act_smoke", "fps.ui.act_flashlight" }

#endif
