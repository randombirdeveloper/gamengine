#ifndef GAME_FPS_RELOAD_TIMELINE_H
#define GAME_FPS_RELOAD_TIMELINE_H
#include "assets/skeletal_types.h"
#include "vfs/vfs_context.h"
#include "game/fps_reload_state_defs.h"
typedef struct FpsReloadTimeline {
    float stages[FPS_RELOAD_STAGE_COUNT];
    float duration;
} FpsReloadTimeline;
ENGINE_NODISCARD EngineResult fps_reload_timeline_from_clip(const AssetSkeletalClip *clip, bool tube, FpsReloadTimeline *out_timeline);
ENGINE_NODISCARD EngineResult fps_reload_timeline_validate(const FpsReloadTimeline *timeline, bool tube);
ENGINE_NODISCARD EngineResult fps_reload_timeline_load(Allocator *allocator, VfsContext *vfs, FpsReloadTimeline *out_magazine, FpsReloadTimeline *out_tube);
#endif
