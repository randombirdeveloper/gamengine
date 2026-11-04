#ifndef TESTS_GAME_TEST_FPS_MAGAZINE_PROPS_DEFS_H
#define TESTS_GAME_TEST_FPS_MAGAZINE_PROPS_DEFS_H

#include "core/core_defs.h"

#define TEST_MAG_PROPS_SUITE "game.fps_magazine_props"
#define TEST_MAG_PROPS_CASE_LIFECYCLE "magazine_props_lifecycle_and_spawn"
#define TEST_MAG_PROPS_CASE_PHYSICS "magazine_props_gravity_and_ground_bounce"
#define TEST_MAG_PROPS_CASE_WRAP "magazine_props_pool_wrap_at_capacity"
#define TEST_MAG_PROPS_CASE_GUARDS "magazine_props_invalid_argument_guards"
#define TEST_MAG_PROPS_CASE_HOSPITAL "magazine_props_hospital_downward_ray_collision"
#define TEST_MAG_PROPS_CASE_SWEPT_WALL "magazine_props_hospital_swept_wall_collision"

#define TEST_MAG_PROPS_DT 0.1f
#define TEST_MAG_PROPS_DT_INVALID (-0.01f)
#define TEST_MAG_SPAWN_HEIGHT 1.5f
#define TEST_MAG_INITIAL_VEL (-2.0f)
#define TEST_MAG_EXPIRE_TIME 10.0f
#define TEST_MAG_COLLISION_STEPS 10U
#define TEST_MAG_HORIZONTAL_SPEED 20.0f
#define TEST_MAG_ROOM0_Z (-18.0f)
#define TEST_MAG_WALL_BOUND_X 10.0f

#endif
