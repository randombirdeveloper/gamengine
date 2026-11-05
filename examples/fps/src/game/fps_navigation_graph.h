#ifndef GAME_FPS_NAVIGATION_GRAPH_H
#define GAME_FPS_NAVIGATION_GRAPH_H
#include "game/fps_monster_navigation.h"
typedef struct FpsNavigationRequest {
    const FpsHospital *hospital;
    Vec3 start;
    Vec3 target;
    float radius;
} FpsNavigationRequest;
ENGINE_NODISCARD EngineResult fps_navigation_graph_search(const FpsNavigationRequest *request, FpsMonsterNavPath *out_path);
#endif
