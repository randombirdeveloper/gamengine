#ifndef TESTS_EDITOR_TEST_EDITOR_PHYSICS_DEBUG_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_PHYSICS_DEBUG_DEFS_H

#include <stdint.h>

#define TEST_PHYSICS_DEBUG_SUITE_NAME "editor.physics_debug"
#define TEST_CASE_PHYSICS_DEBUG_INIT "editor_physics_debug_init_and_toggle"
#define TEST_CASE_PHYSICS_DEBUG_DRAW "editor_physics_debug_draw_primitives"
#define TEST_CASE_PHYSICS_DEBUG_INVALID "editor_physics_debug_invalid_arguments"

#define TEST_PHYSICS_FB_W 64U
#define TEST_PHYSICS_FB_H 64U
#define TEST_PHYSICS_FB_PIXELS (64U * 64U)

#define TEST_BOX_MIN_X 10
#define TEST_BOX_MIN_Y 10
#define TEST_BOX_MAX_X 30
#define TEST_BOX_MAX_Y 30

#define TEST_CIRCLE_CX 20
#define TEST_CIRCLE_CY 20
#define TEST_CIRCLE_R 8

#endif
