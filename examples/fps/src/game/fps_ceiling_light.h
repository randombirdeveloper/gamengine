#ifndef GAME_FPS_CEILING_LIGHT_H
#define GAME_FPS_CEILING_LIGHT_H
#include "game/fps_room_light.h"
#include "game/fps_render_settings.h"
#include "game/fps_surface_query.h"
#include "gameplay/game_save_manager_defs.h"
ENGINE_NODISCARD EngineResult fps_ceiling_light_configure(
    FpsRoomLightManager *manager, const FpsHospital *hospital, const FpsRenderSettings *settings);
ENGINE_NODISCARD EngineResult fps_ceiling_light_break(FpsRoomLightManager *manager, uint32_t room_index);
ENGINE_NODISCARD EngineResult fps_ceiling_light_trace(
    const FpsRoomLightManager *manager, Ray3 ray, float maximum, FpsSurfaceHit *in_out_hit);
ENGINE_NODISCARD EngineResult fps_ceiling_light_save(const FpsRoomLightManager *manager, GameSaveData *save);
ENGINE_NODISCARD EngineResult fps_ceiling_light_load(FpsRoomLightManager *manager, const GameSaveData *save);
#endif
