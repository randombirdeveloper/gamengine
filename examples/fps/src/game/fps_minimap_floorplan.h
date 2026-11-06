#ifndef GAME_FPS_MINIMAP_FLOORPLAN_H
#define GAME_FPS_MINIMAP_FLOORPLAN_H

#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "game/fps_hospital.h"
#include "game/fps_minimap_floorplan_defs.h"
#include "game/fps_ui_renderer.h"

ENGINE_NODISCARD EngineResult fps_minimap_floorplan_compute(
    const FpsRenderSnapshot *snapshot,
    const FpsHospital *hospital,
    UiRect minimap_rect,
    float radar_range,
    FpsMinimapFloorplan *out_plan);

ENGINE_NODISCARD EngineResult fps_minimap_floorplan_draw(
    FpsUiRenderer *renderer,
    const FpsMinimapFloorplan *plan);

#endif
