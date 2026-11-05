#ifndef TEST_GAME_FPS_INTERACTION_FOCUS_DEFS_H
#define TEST_GAME_FPS_INTERACTION_FOCUS_DEFS_H

#include "game/fps_interaction_focus_defs.h"
#include "game/test_fps_hud_texts_defs.h"

#define TEST_FPS_FOCUS_SUITE_NAME "fps_interaction_focus"
#define TEST_FPS_FOCUS_CASE_EVALUATE_AND_LOS "evaluate_and_los_bounds"
#define TEST_FPS_FOCUS_CASE_HYSTERESIS_LINGER_DESPAWN "hysteresis_linger_despawn"
#define TEST_FPS_FOCUS_CASE_TOOLTIP_REBIND_AND_LOCALE "tooltip_rebind_and_locale"
#define TEST_FPS_FOCUS_CASE_INVALID_ARGS "invalid_args"

#define TEST_FPS_FOCUS_PLAYER_X ((float)0.0f)
#define TEST_FPS_FOCUS_PLAYER_Z ((float)-12.0f)
#define TEST_FPS_FOCUS_OUT_OF_REACH_Z ((float)-16.0f)
#define TEST_FPS_FOCUS_BEHIND_DOOR_Z ((float)-9.2f)
#define TEST_FPS_FOCUS_YAW_NORTH ((float)0.0f)
#define TEST_FPS_FOCUS_YAW_SOUTH ((float)180.0f)
#define TEST_FPS_FOCUS_YAW_SLIGHT_LEFT ((float)-12.0f)
#define TEST_FPS_FOCUS_YAW_RIGHT ((float)20.0f)
#define TEST_FPS_FOCUS_PROP_LEFT_X ((float)-0.45f)
#define TEST_FPS_FOCUS_PROP_RIGHT_X ((float)0.65f)
#define TEST_FPS_FOCUS_PROP_Z ((float)-10.4f)
#define TEST_FPS_FOCUS_DT_SMALL ((float)0.016f)
#define TEST_FPS_FOCUS_DT_EXPIRE ((float)0.10f)
#define TEST_FPS_FOCUS_GEN_NEXT 2U
#define TEST_FPS_FOCUS_ACTION_ID 10U
#define TEST_FPS_FOCUS_ACTION_CAP 8U

#define TEST_FPS_FOCUS_EN_CAT "[input.keys]\nkey_e = \"E\"\nkey_f = \"F\"\n[fps.interact]\nprompt_template = \"[{key}] {action}\"\nlocked_template = \"[{key}] {action}\"\ndoor_open = \"OPEN DOOR\"\ndoor_locked = \"LOCKED\"\n"
#define TEST_FPS_FOCUS_TR_CAT "[input.keys]\nkey_e = \"E\"\nkey_f = \"F\"\n[fps.interact]\nprompt_template = \"[{key}] {action}\"\nlocked_template = \"[{key}] {action}\"\ndoor_open = \"KAPIYI AÇ\"\ndoor_locked = \"KİLİTLİ\"\n"

#define TEST_FPS_FOCUS_EXPECTED_EN_E "[E] OPEN DOOR"
#define TEST_FPS_FOCUS_EXPECTED_EN_F "[F] OPEN DOOR"
#define TEST_FPS_FOCUS_EXPECTED_TR_F "[F] KAPIYI AÇ"
#define TEST_FPS_FOCUS_EXPECTED_LOCKED_F "[F] KİLİTLİ"

#endif
