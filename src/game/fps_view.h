#ifndef GAME_FPS_VIEW_H
#define GAME_FPS_VIEW_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_view_defs.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"
#include "vfs/vfs_context.h"

typedef struct FpsView FpsView;
struct FpsHudTexts;
void fps_view_set_hud_texts(FpsView *view, const struct FpsHudTexts *texts);
ENGINE_NODISCARD EngineResult fps_view_update(FpsView *view, const FpsRenderSnapshot *game, float delta_seconds);

void fps_view_load_assets(
    FpsView *view,
    VfsContext *vfs);

ENGINE_NODISCARD EngineResult fps_view_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    FpsView **out_view);

EngineResult fps_view_destroy(
    FpsView *view);

ENGINE_NODISCARD EngineResult fps_view_render(
    FpsView *view,
    const FpsRenderSnapshot *game,
    PlatformWindow *window,
    float delta_seconds);

ENGINE_NODISCARD const uint32_t *fps_view_get_pixel_buffer(
    const FpsView *view);

ENGINE_NODISCARD uint32_t *fps_view_get_pixels_mut(
    FpsView *view);

ENGINE_NODISCARD uint32_t fps_view_get_width(
    const FpsView *view);

ENGINE_NODISCARD uint32_t fps_view_get_height(
    const FpsView *view);

#endif
