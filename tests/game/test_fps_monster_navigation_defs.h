#ifndef TEST_FPS_MONSTER_NAVIGATION_DEFS_H
#define TEST_FPS_MONSTER_NAVIGATION_DEFS_H

#define TEST_MONSTER_NAV_SUITE "game.fps_monster_navigation"
#define TEST_MONSTER_NAV_CASE_INIT "init_and_invalidate"
#define TEST_MONSTER_NAV_CASE_DIRECT "direct_path_unblocked"
#define TEST_MONSTER_NAV_CASE_DOORWAY "door_waypoint_when_blocked"
#define TEST_MONSTER_NAV_CASE_AVOIDANCE "arrival_and_stuck_avoidance"
#define TEST_MONSTER_NAV_CASE_GUARDS "invalid_argument_guards"

#define TEST_MONSTER_NAV_REV_ONE 1U
#define TEST_MONSTER_NAV_DT 0.1f
#define TEST_MONSTER_NAV_DT_LONG 1.5f
#define TEST_MONSTER_NAV_DT_INVALID (-0.1f)

#endif
