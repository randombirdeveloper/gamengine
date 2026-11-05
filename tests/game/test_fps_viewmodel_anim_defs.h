#ifndef TESTS_GAME_TEST_FPS_VIEWMODEL_ANIM_DEFS_H
#define TESTS_GAME_TEST_FPS_VIEWMODEL_ANIM_DEFS_H

#include "core/core_defs.h"

#define TEST_VM_ANIM_SUITE "game.fps_viewmodel_anim"
#define TEST_VM_ANIM_CASE_LIFECYCLE "viewmodel_anim_lifecycle_and_play"
#define TEST_VM_ANIM_CASE_SWING "viewmodel_anim_swing_transformation"
#define TEST_VM_ANIM_CASE_EQUIP "viewmodel_anim_equip_and_reload"
#define TEST_VM_ANIM_CASE_GUARDS "viewmodel_anim_invalid_argument_guards"
#define TEST_VM_ANIM_CASE_FIRE "fire_kick_raises_forward_barrel"
#define TEST_VM_ANIM_CASE_TRICK "weapon_trick_lifts_and_rotates"
#define TEST_VM_ANIM_CASE_ZERO_DEV "weapon_trick_zero_deviation_at_end"

#define TEST_VM_ANIM_DT 0.05f
#define TEST_VM_ANIM_DT_INVALID (-0.01f)
#define TEST_VM_ANIM_INVALID_STATE 99U

#define TEST_VM_ANIM_SWING_STEP_WINDUP 0.04f
#define TEST_VM_ANIM_SWING_STEP_ACTIVE 0.12f
#define TEST_VM_ANIM_SWING_STEP_FINISH 0.25f
#define TEST_VM_ANIM_RELOAD_MID 1.0f
#define TEST_VM_ANIM_TRICK_MID 0.0625f
#define TEST_VM_ANIM_TRICK_STEP_LIFT 0.20f
#define TEST_VM_ANIM_TRICK_STEP_SPIN 0.35f
#define TEST_VM_ANIM_EPSILON 0.001f

#endif
