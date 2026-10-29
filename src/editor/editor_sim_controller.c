#include "editor/editor_sim_controller.h"
#include <string.h>

static const float TIME_SCALES[SIM_TOTAL_TIME_SCALES] = {
    SIM_MULT_0_1X, SIM_MULT_0_25X, SIM_MULT_0_5X,
    SIM_MULT_1_0X, SIM_MULT_2_0X, SIM_MULT_4_0X
};

static const char *TIME_SCALE_LABELS[SIM_TOTAL_TIME_SCALES] = {
    SIM_LABEL_0_1X, SIM_LABEL_0_25X, SIM_LABEL_0_5X,
    SIM_LABEL_1_0X, SIM_LABEL_2_0X, SIM_LABEL_4_0X
};

EngineResult editor_sim_controller_init(
    EditorSimController *ctrl)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctrl, (int)SIM_ZERO_U32, sizeof(EditorSimController));
    ctrl->time_scale_index = SIM_DEFAULT_TIME_SCALE_IDX;
    ctrl->stepped_ticks_count = SIM_ZERO_U32;
    ctrl->step_requested = false;
    ctrl->pause_on_collision = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_sim_controller_request_step(
    EditorSimController *ctrl)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->step_requested = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_sim_controller_consume_step(
    EditorSimController *ctrl,
    bool *out_should_step)
{
    if (ctrl == NULL || out_should_step == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_should_step = ctrl->step_requested;
    if (ctrl->step_requested) {
        ctrl->step_requested = false;
        ctrl->stepped_ticks_count += SIM_ONE_U32;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_sim_controller_set_time_scale_index(
    EditorSimController *ctrl,
    uint32_t index)
{
    if (ctrl == NULL || index >= SIM_TOTAL_TIME_SCALES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->time_scale_index = index;
    return ENGINE_RESULT_OK;
}

EngineResult editor_sim_controller_cycle_time_scale(
    EditorSimController *ctrl)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->time_scale_index = (ctrl->time_scale_index + SIM_ONE_U32) % SIM_TOTAL_TIME_SCALES;
    return ENGINE_RESULT_OK;
}

float editor_sim_controller_get_time_scale_multiplier(
    const EditorSimController *ctrl)
{
    if (ctrl == NULL || ctrl->time_scale_index >= SIM_TOTAL_TIME_SCALES) {
        return SIM_DEFAULT_MULTIPLIER;
    }
    return TIME_SCALES[ctrl->time_scale_index];
}

const char *editor_sim_controller_get_time_scale_label(
    const EditorSimController *ctrl)
{
    if (ctrl == NULL || ctrl->time_scale_index >= SIM_TOTAL_TIME_SCALES) {
        return SIM_LABEL_1_0X;
    }
    return TIME_SCALE_LABELS[ctrl->time_scale_index];
}

EngineResult editor_sim_controller_set_pause_on_collision(
    EditorSimController *ctrl,
    bool enabled)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->pause_on_collision = enabled;
    return ENGINE_RESULT_OK;
}
