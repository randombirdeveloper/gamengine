#ifndef INPUT_INPUT_MANAGER_H
#define INPUT_INPUT_MANAGER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "i18n/i18n_context.h"
#include "input/input_action_map.h"
#include "input/input_device_state.h"
#include "vfs/vfs_context.h"

typedef struct InputManager InputManager;

ENGINE_NODISCARD EngineResult input_manager_create(
    Allocator *allocator,
    const VfsContext *vfs,
    StringView config_uri,
    InputManager **out_manager);

ENGINE_NODISCARD EngineResult input_manager_destroy(
    InputManager *manager);

void input_manager_new_frame(
    InputManager *manager);

void input_manager_consume_step(
    InputManager *manager);

void input_manager_process_event(
    InputManager *manager,
    const PlatformEvent *event);

bool input_manager_is_action_down(
    const InputManager *manager,
    StringId action_id);

bool input_manager_is_action_pressed(
    const InputManager *manager,
    StringId action_id);

bool input_manager_is_action_released(
    const InputManager *manager,
    StringId action_id);

float input_manager_get_axis_1d(
    const InputManager *manager,
    StringId axis_id);

void input_manager_get_axis_2d(
    const InputManager *manager,
    StringId axis_id,
    float *out_x,
    float *out_y);

void input_manager_get_axis_3d(
    const InputManager *manager,
    StringId axis_id,
    float *out_x,
    float *out_y,
    float *out_z);

ENGINE_NODISCARD EngineResult input_manager_get_action_prompt(
    const InputManager *manager,
    I18nContext *i18n,
    StringView prompt_key,
    StringView *out_prompt);

InputActionMap *input_manager_action_map(
    InputManager *manager);

InputDeviceState *input_manager_device_state(
    InputManager *manager);

#endif
