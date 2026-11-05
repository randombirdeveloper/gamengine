#ifndef GAME_FPS_SCOPE_OVERLAY_H
#define GAME_FPS_SCOPE_OVERLAY_H

#include "core/engine_result.h"
#include "game/fps_scope_overlay_defs.h"

EngineResult fps_scope_overlay_calculate(
    bool overlay_active,
    float blend,
    uint32_t screen_width,
    uint32_t screen_height,
    Vec2 sway_offset,
    float lens_ratio,
    FpsScopeGeometry *out_geometry);

float fps_scope_overlay_crosshair_alpha(
    uint32_t weapon_slot,
    float blend);

struct FpsUiRenderer;
typedef struct FpsUiRenderer FpsUiRenderer;
struct FpsRenderSnapshot;
typedef struct FpsRenderSnapshot FpsRenderSnapshot;

ENGINE_NODISCARD EngineResult fps_scope_overlay_build_widgets(
    FpsUiRenderer *renderer,
    const FpsRenderSnapshot *snapshot);

#endif
