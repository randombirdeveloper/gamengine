#ifndef EDITOR_EDITOR_SIM_CONTROLLER_H
#define EDITOR_EDITOR_SIM_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_sim_controller_defs.h"

typedef struct EditorSimController {
    uint32_t time_scale_index;
    uint32_t stepped_ticks_count;
    bool step_requested;
    bool pause_on_collision;
} EditorSimController;

ENGINE_NODISCARD EngineResult editor_sim_controller_init(
    EditorSimController *ctrl);

ENGINE_NODISCARD EngineResult editor_sim_controller_request_step(
    EditorSimController *ctrl);

ENGINE_NODISCARD EngineResult editor_sim_controller_consume_step(
    EditorSimController *ctrl,
    bool *out_should_step);

ENGINE_NODISCARD EngineResult editor_sim_controller_set_time_scale_index(
    EditorSimController *ctrl,
    uint32_t index);

ENGINE_NODISCARD EngineResult editor_sim_controller_cycle_time_scale(
    EditorSimController *ctrl);

float editor_sim_controller_get_time_scale_multiplier(
    const EditorSimController *ctrl);

const char *editor_sim_controller_get_time_scale_label(
    const EditorSimController *ctrl);

ENGINE_NODISCARD EngineResult editor_sim_controller_set_pause_on_collision(
    EditorSimController *ctrl,
    bool enabled);

#endif
