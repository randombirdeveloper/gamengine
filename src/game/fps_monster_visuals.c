#include "game/fps_monster_visuals.h"
#include <stddef.h>
#include "game/fps_monster_defs.h"

EngineResult fps_monster_visuals_get_profile(
    uint32_t kind,
    FpsMonsterVisualProfile *out_profile)
{
    if (out_profile == NULL || kind >= FPS_MONSTER_KIND_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (kind == FPS_MONSTER_CRAWLER) {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_CRAWLER_EYE_HEIGHT,
            FPS_MONSTER_CRAWLER_BODY_RADIUS,
            FPS_MONSTER_CRAWLER_BODY_HEIGHT,
            FPS_MONSTER_CRAWLER_SCALE,
            FPS_MONSTER_CRAWLER_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    } else if (kind == FPS_MONSTER_TANK) {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_TANK_EYE_HEIGHT,
            FPS_MONSTER_TANK_BODY_RADIUS,
            FPS_MONSTER_TANK_BODY_HEIGHT,
            FPS_MONSTER_TANK_SCALE,
            FPS_MONSTER_TANK_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    } else if (kind == FPS_MONSTER_GOLEM) {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_GOLEM_EYE_HEIGHT,
            FPS_MONSTER_GOLEM_BODY_RADIUS,
            FPS_MONSTER_GOLEM_BODY_HEIGHT,
            FPS_MONSTER_GOLEM_SCALE,
            FPS_MONSTER_GOLEM_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    } else if (kind == FPS_MONSTER_MUTANT) {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_MUTANT_EYE_HEIGHT,
            FPS_MONSTER_MUTANT_BODY_RADIUS,
            FPS_MONSTER_MUTANT_BODY_HEIGHT,
            FPS_MONSTER_MUTANT_SCALE,
            FPS_MONSTER_MUTANT_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    } else if (kind == FPS_MONSTER_BRUTE) {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_BRUTE_EYE_HEIGHT,
            FPS_MONSTER_BRUTE_BODY_RADIUS,
            FPS_MONSTER_BRUTE_BODY_HEIGHT,
            FPS_MONSTER_BRUTE_SCALE,
            FPS_MONSTER_BRUTE_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    } else {
        *out_profile = (FpsMonsterVisualProfile){
            FPS_MONSTER_ZOMBIE_EYE_HEIGHT,
            FPS_MONSTER_ZOMBIE_BODY_RADIUS,
            FPS_MONSTER_ZOMBIE_BODY_HEIGHT,
            FPS_MONSTER_ZOMBIE_SCALE,
            FPS_MONSTER_ZOMBIE_HEAD_Y,
            FPS_MONSTER_SMESH_KEY,
            FPS_MONSTER_SKEL_KEY,
            FPS_MONSTER_CLIP_IDLE,
            FPS_MONSTER_CLIP_WALK
        };
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_visuals_get_head_anchor(
    uint32_t kind,
    Vec3 base_position,
    Vec3 *out_head_anchor)
{
    if (out_head_anchor == NULL || kind >= FPS_MONSTER_KIND_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsMonsterVisualProfile profile = {0};
    EngineResult status = fps_monster_visuals_get_profile(kind, &profile);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    Vec3 anchor = base_position;
    anchor.y += profile.head_anchor_y;
    *out_head_anchor = anchor;
    return ENGINE_RESULT_OK;
}
