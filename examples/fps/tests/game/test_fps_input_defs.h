#ifndef TESTS_GAME_TEST_FPS_INPUT_DEFS_H
#define TESTS_GAME_TEST_FPS_INPUT_DEFS_H

#define TEST_FPS_INPUT_SUITE "fps_input"
#define TEST_FPS_INPUT_CASE "fixed_step_actions_rebinding_and_edge_consumption"
#define TEST_FPS_INPUT_CONFIG "[fps.input]\nmouse_sensitivity = 0.18\nturn_speed_degrees = 90.0\n\n[fps.interaction]\ndistance = 3.0\n"
#define TEST_FPS_INPUT_BINDINGS "[actions]\njump = \"key:space\"\nfire = \"mouse:left\"\ninteract = \"key:e\"\npause = \"key:escape\"\nfps_locale = \"key:f10\"\nfps_restart = \"key:r\"\n\nfps_forward = \"key:w\"\nfps_back = \"key:s\"\nfps_left = \"key:a\"\nfps_right = \"key:d\"\nfps_sprint = \"key:lshift\"\nfps_sprint_right = \"key:rshift\"\nreload = \"key:r\"\nfps_crouch = \"key:c\"\nfps_prone = \"key:z\"\nfps_slot1 = \"key:1\"\nfps_slot2 = \"key:2\"\nfps_slot3 = \"key:3\"\nfps_slot4 = \"key:4\"\nfps_slot5 = \"key:5\"\nfps_slot6 = \"key:6\"\nfps_look_left = \"key:left\"\nfps_look_right = \"key:right\"\nfps_look_up = \"key:up\"\nfps_look_down = \"key:down\"\nfps_throw_grenade = \"key:g\"\nfps_throw_flash = \"key:h\"\nfps_weapon_trick = \"key:f\"\nfps_throw_weapon = \"key:t\"\nfps_throw_rock = \"key:v\"\nfps_aim = \"mouse:right\"\nfps_zoom_cycle = \"key:x\"\nfps_hold_breath = \"key:lshift\"\nfps_shop = \"key:b\"\nfps_binoculars = \"key:q\"\nfps_binoculars_mode = \"key:n\"\nfps_map_toggle = \"key:m\"\nfps_quick_save = \"key:f5\"\nfps_throw_smoke = \"key:j\"\nfps_flashlight = \"key:l\"\n\n[axes_2d]\nmove = \"key:d,key:a,key:w,key:s\"\n\n[axes_3d]\nmove_3d = \"key:d,key:a,key:w,key:s,key:e,key:q\"\n"
#define TEST_FPS_INPUT_DELTA (0.016F)
#define TEST_FPS_INPUT_FIRE_NAME "fire"

#define TEST_FPS_INPUT_APPLICATION_CASE "application_actions_while_paused_and_settings_oom"

#endif
