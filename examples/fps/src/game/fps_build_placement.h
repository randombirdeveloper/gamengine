#ifndef GAME_FPS_BUILD_PLACEMENT_H
#define GAME_FPS_BUILD_PLACEMENT_H
#include "game/fps_build_wall.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
typedef struct FpsBuildPlacementRequest {
    const FpsHospital *hospital;
    const FpsBuildWallManager *walls;
    const FpsPlayer *player;
    float distance;
} FpsBuildPlacementRequest;
ENGINE_NODISCARD EngineResult fps_build_placement_query(
    const FpsBuildPlacementRequest *request, Vec3 *out_position, bool *out_valid);
typedef struct FpsGame FpsGame;
ENGINE_NODISCARD EngineResult fps_build_placement_try(FpsGame *game, bool *out_placed);
#endif
