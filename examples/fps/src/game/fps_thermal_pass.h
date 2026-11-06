#ifndef GAME_FPS_THERMAL_PASS_H
#define GAME_FPS_THERMAL_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_thermal_pass_defs.h"
#include "game/fps_ui_renderer.h"

ENGINE_NODISCARD EngineResult fps_thermal_pass_draw_optics(
    FpsUiRenderer *renderer,
    float screen_w,
    float screen_h,
    float blend,
    uint32_t mode);

ENGINE_NODISCARD EngineResult fps_thermal_pass_draw_reticle(
    FpsUiRenderer *renderer,
    float screen_w,
    float screen_h,
    float blend,
    const FpsThermalTelemetry *telem);

ENGINE_NODISCARD EngineResult fps_thermal_pass_draw_heat_target(
    FpsUiRenderer *renderer,
    Vec2 screen_pos,
    float width,
    float height,
    uint32_t mode,
    float intensity);

#endif
