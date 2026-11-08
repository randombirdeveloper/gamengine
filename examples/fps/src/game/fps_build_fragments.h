#ifndef GAME_FPS_BUILD_FRAGMENTS_H
#define GAME_FPS_BUILD_FRAGMENTS_H
#include "game/fps_build_wall.h"
#include "math/quat.h"
typedef struct FpsBuildFragment {
    Vec3 position;
    Vec3 scale;
    Quat rotation;
    uint32_t color;
    bool visible;
} FpsBuildFragment;
ENGINE_NODISCARD EngineResult fps_build_fragments_step(FpsBuildWallManager *manager, float delta_time);
ENGINE_NODISCARD EngineResult fps_build_fragments_query(
    const FpsBuildWallManager *manager, uint32_t wall_index, uint32_t fragment_index, FpsBuildFragment *out_fragment);
#endif
