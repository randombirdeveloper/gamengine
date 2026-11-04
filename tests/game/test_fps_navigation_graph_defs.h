#ifndef TEST_GAME_FPS_NAVIGATION_GRAPH_DEFS_H
#define TEST_GAME_FPS_NAVIGATION_GRAPH_DEFS_H
#define TEST_NAV_GRAPH_SUITE "game.fps_navigation_graph"
#define TEST_NAV_GRAPH_ROUTE "alternative_route_closed_doors_and_runtime_stop"
#define TEST_NAV_GRAPH_PROP "furniture_detour_and_revision_invalidation"
#define TEST_NAV_GRAPH_GUARDS "invalid_and_nonfinite_input"
#define TEST_NAV_GRAPH_SETTINGS "required_navigation_settings_and_bounds"
#define TEST_NAV_GRAPH_INVALID_SETTINGS "[fps.navigation]\nwaypoint_reach = 0.35\ntarget_displacement = 1.5\nstuck_timeout = 1.0\nstuck_speed = 0.1\navoidance_force = 1.2\nclearance = 0.0\n"
#define TEST_NAV_GRAPH_START_ROOM 2U
#define TEST_NAV_GRAPH_TARGET_ROOM 4U
#define TEST_NAV_GRAPH_CLOSED_DOOR 4U
#define TEST_NAV_GRAPH_LOCAL_OFFSET 4.0f
#define TEST_NAV_GRAPH_PROP_SIZE 2.0f
#define TEST_NAV_GRAPH_DELTA 0.1f
#define TEST_NAV_GRAPH_CLEARANCE "agent_radius_respects_narrow_furniture_gap"
#define TEST_NAV_GRAPH_BARRIER_OFFSET 4.6f
#define TEST_NAV_GRAPH_BARRIER_LENGTH 8.0f
#define TEST_NAV_GRAPH_INVALID_BUDGET "[fps.navigation]\nwaypoint_reach = 0.35\ntarget_displacement = 1.5\nstuck_timeout = 1.0\nstuck_speed = 0.1\navoidance_force = 1.2\nclearance = 0.6\npath_queries_per_tick = 0\n"
#endif
