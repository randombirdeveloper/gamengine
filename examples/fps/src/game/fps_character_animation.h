#ifndef GAME_FPS_CHARACTER_ANIMATION_H
#define GAME_FPS_CHARACTER_ANIMATION_H
#include "game/fps_gpu_view_types.h"
#include "game/fps_render_snapshot.h"
ENGINE_NODISCARD EngineResult fps_character_animation_monster(FpsGpuView *view, const FpsRenderMonster *monster, uint32_t index, bool *out_visible);
ENGINE_NODISCARD EngineResult fps_character_animation_arms(FpsGpuView *view, const FpsRenderSnapshot *snapshot);
#endif
