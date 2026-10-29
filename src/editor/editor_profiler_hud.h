#ifndef EDITOR_EDITOR_PROFILER_HUD_H
#define EDITOR_EDITOR_PROFILER_HUD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_profiler_hud_defs.h"

typedef struct EditorProfilerHud {
    float current_fps;
    float frame_time_ms;
    uint32_t draw_calls;
    size_t active_memory_kb;
    size_t peak_memory_kb;
    bool is_visible;
} EditorProfilerHud;

ENGINE_NODISCARD EngineResult editor_profiler_hud_init(
    EditorProfilerHud *hud);

ENGINE_NODISCARD EngineResult editor_profiler_hud_set_visible(
    EditorProfilerHud *hud,
    bool visible);

ENGINE_NODISCARD bool editor_profiler_hud_is_visible(
    const EditorProfilerHud *hud);

ENGINE_NODISCARD EngineResult editor_profiler_hud_update_frame(
    EditorProfilerHud *hud,
    float delta_sec,
    uint32_t draw_calls,
    size_t active_bytes,
    size_t peak_bytes);

ENGINE_NODISCARD EngineResult editor_profiler_hud_render(
    const EditorProfilerHud *hud,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    float pos_x,
    float pos_y);

#endif
