#ifndef GAME_FPS_NAVIGATION_TYPES_H
#define GAME_FPS_NAVIGATION_TYPES_H
typedef struct FpsNavigationSettings {
    float waypoint_reach;
    float target_displacement;
    float stuck_timeout;
    float stuck_speed;
    float avoidance_force;
    float clearance;
} FpsNavigationSettings;
#endif
