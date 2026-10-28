#ifndef INPUT_INPUT_DEFS_H
#define INPUT_INPUT_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "platform/platform_defs.h"

#define INPUT_KEY_STATE_UP ((uint8_t)0U)
#define INPUT_KEY_STATE_DOWN ((uint8_t)1U)

#define INPUT_MOUSE_BUTTON_COUNT ((size_t)PLATFORM_MOUSE_BUTTON_COUNT)
#define INPUT_GAMEPAD_BUTTON_COUNT ((size_t)PLATFORM_GAMEPAD_BUTTON_COUNT)
#define INPUT_GAMEPAD_AXIS_COUNT ((size_t)PLATFORM_GAMEPAD_AXIS_COUNT)
#define INPUT_MAX_GAMEPADS ((size_t)PLATFORM_MAX_GAMEPAD_SLOTS)

#define INPUT_DEADZONE_RADIAL_DEFAULT (0.15f)
#define INPUT_TRIGGER_THRESHOLD_DEFAULT (0.1f)
#define INPUT_AXIS_MIN (-1.0f)
#define INPUT_AXIS_MAX (1.0f)
#define INPUT_AXIS_ZERO (0.0f)

#define INPUT_MAX_ACTION_NAME_BYTES ((size_t)32U)
#define INPUT_MAX_BINDINGS_PER_ACTION ((size_t)8U)
#define INPUT_MAX_ACTIONS ((size_t)64U)
#define INPUT_MAX_AXES ((size_t)16U)
#define INPUT_MAX_CONTEXTS ((size_t)8U)
#define INPUT_STRING_POOL_BYTES ((size_t)1024U)

#define INPUT_STR_MOUSE_LEFT "left"
#define INPUT_STR_MOUSE_MIDDLE "middle"
#define INPUT_STR_MOUSE_RIGHT "right"
#define INPUT_STR_MOUSE_X1 "x1"
#define INPUT_STR_MOUSE_X2 "x2"

#define INPUT_STR_GP_SOUTH "south"
#define INPUT_STR_GP_EAST "east"
#define INPUT_STR_GP_WEST "west"
#define INPUT_STR_GP_NORTH "north"
#define INPUT_STR_GP_START "start"
#define INPUT_STR_GP_BACK "back"

#define INPUT_PREFIX_KEY "key:"
#define INPUT_PREFIX_MOUSE "mouse:"
#define INPUT_PREFIX_GAMEPAD "gamepad:"

#define INPUT_SECTION_ACTIONS "actions."
#define INPUT_SECTION_AXES_2D "axes_2d."
#define INPUT_SECTION_AXES_3D "axes_3d."

#define INPUT_CHAR_COMMA ','

#define INPUT_AXIS_3D_COMMAS ((size_t)5U)
#define INPUT_AXIS_3D_PARTS ((size_t)6U)

#define INPUT_PART_INDEX_0 ((size_t)0U)
#define INPUT_PART_INDEX_1 ((size_t)1U)
#define INPUT_PART_INDEX_2 ((size_t)2U)
#define INPUT_PART_INDEX_3 ((size_t)3U)
#define INPUT_PART_INDEX_4 ((size_t)4U)
#define INPUT_PART_INDEX_5 ((size_t)5U)

#endif
