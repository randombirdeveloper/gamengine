#include "input/input_manager.h"
#include <string.h>
#include "core/core_defs.h"
#include "input/input_binding_loader.h"
#include "input/input_binding_prompt.h"
#include "memory/memory_defs.h"

struct InputManager {
    Allocator *allocator;
    InputDeviceState device_state;
    InputActionMap *action_map;
};

EngineResult input_manager_create(
    Allocator *allocator, const VfsContext *vfs, StringView config_uri, InputManager **out_manager)
{
    InputManager *mgr = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || out_manager == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(InputManager), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mgr);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    mgr->allocator = allocator;
    status = input_device_state_init(&mgr->device_state, INPUT_DEADZONE_RADIAL_DEFAULT, INPUT_TRIGGER_THRESHOLD_DEFAULT);
    if (status == ENGINE_RESULT_OK) {
        status = input_action_map_create(allocator, &mgr->action_map);
    }
    if (status == ENGINE_RESULT_OK && vfs != NULL && !string_view_is_empty(config_uri)) {
        status = input_binding_loader_load_vfs(mgr->action_map, vfs, config_uri, allocator);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(input_manager_destroy(mgr));
        return status;
    }
    *out_manager = mgr;
    return ENGINE_RESULT_OK;
}

EngineResult input_manager_destroy(InputManager *manager)
{
    Allocator *allocator = NULL;
    if (manager == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = manager->allocator;
    if (manager->action_map != NULL) {
        engine_result_ignore(input_action_map_destroy(manager->action_map));
    }
    return allocator_free(allocator, manager, sizeof(InputManager));
}

void input_manager_new_frame(InputManager *manager)
{
    if (manager != NULL) {
        input_device_state_new_frame(&manager->device_state);
    }
}

void input_manager_consume_step(InputManager *manager)
{
    if (manager != NULL) {
        input_device_state_consume_step(&manager->device_state);
    }
}

void input_manager_process_event(InputManager *manager, const PlatformEvent *event)
{
    if (manager != NULL && event != NULL) {
        input_device_state_process_event(&manager->device_state, event);
    }
}

bool input_manager_is_action_down(const InputManager *manager, StringId action_id)
{
    return (manager != NULL) ? input_action_map_is_action_down(manager->action_map, &manager->device_state, action_id)
                             : false;
}

bool input_manager_is_action_pressed(const InputManager *manager, StringId action_id)
{
    return (manager != NULL)
               ? input_action_map_is_action_pressed(manager->action_map, &manager->device_state, action_id)
               : false;
}

bool input_manager_is_action_released(const InputManager *manager, StringId action_id)
{
    return (manager != NULL)
               ? input_action_map_is_action_released(manager->action_map, &manager->device_state, action_id)
               : false;
}

float input_manager_get_axis_1d(const InputManager *manager, StringId axis_id)
{
    return (manager != NULL) ? input_action_map_evaluate_axis_1d(manager->action_map, &manager->device_state, axis_id)
                             : INPUT_AXIS_ZERO;
}

void input_manager_get_axis_2d(
    const InputManager *manager, StringId axis_id, float *out_x, float *out_y)
{
    if (manager != NULL) {
        Vec3 value = {0};
        input_action_map_evaluate_axis_2d(manager->action_map, &manager->device_state, axis_id, &value);
        if (out_x != NULL) { *out_x = value.x; }
        if (out_y != NULL) { *out_y = value.y; }
    } else {
        if (out_x != NULL) { *out_x = INPUT_AXIS_ZERO; }
        if (out_y != NULL) { *out_y = INPUT_AXIS_ZERO; }
    }
}

void input_manager_get_axis_3d(InputManager *manager, StringId axis_id, Vec3 *out_value)
{
    input_action_map_evaluate_axis_3d(manager != NULL ? manager->action_map : NULL,
        manager != NULL ? &manager->device_state : NULL, axis_id, out_value);
}

EngineResult input_manager_get_action_prompt(
    const InputManager *manager, I18nContext *i18n, StringView prompt_key, StringView *out_prompt)
{
    if (manager == NULL || i18n == NULL || string_view_is_empty(prompt_key) || out_prompt == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = input_binding_prompt_get(manager->action_map, i18n, prompt_key, out_prompt);
    return status == ENGINE_RESULT_ERR_NOT_FOUND ? i18n_get_text_by_key(i18n, prompt_key, out_prompt) : status;
}

InputActionMap *input_manager_action_map(InputManager *manager)
{
    return (manager != NULL) ? manager->action_map : NULL;
}

InputDeviceState *input_manager_device_state(InputManager *manager)
{
    return (manager != NULL) ? &manager->device_state : NULL;
}
