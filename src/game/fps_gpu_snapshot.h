#ifndef GAME_FPS_GPU_SNAPSHOT_H
#define GAME_FPS_GPU_SNAPSHOT_H
#include "game/fps_render_snapshot.h"
#include "game/fps_gpu_view.h"
#include "game/fps_game_module.h"
ENGINE_NODISCARD EngineResult fps_gpu_snapshot_save(FpsGpuView *view, const FpsRenderSnapshot *game, VfsContext *vfs,
    StringView uri, uint32_t width, uint32_t height);
ENGINE_NODISCARD EngineResult fps_game_module_save_snapshot(FpsGameModule *module, StringView uri, uint32_t variant);
#endif
