#ifndef INPUT_INPUT_ACTION_MAP_H
#define INPUT_INPUT_ACTION_MAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/string_intern.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "input/input_defs.h"
#include "input/input_device_state.h"
#include "math/math_defs.h"

typedef enum InputBindingType {
    INPUT_BINDING_KEY = 0,
    INPUT_BINDING_MOUSE_BUTTON = 1,
    INPUT_BINDING_GAMEPAD_BUTTON = 2,
    INPUT_BINDING_GAMEPAD_AXIS = 3
} InputBindingType;

typedef struct InputBinding {
    InputBindingType type;
    uint32_t device_slot;
    uint32_t code;
    float scale;
} InputBinding;

typedef struct Axis1DDesc {
    StringId axis_id;
    InputBinding pos_binding;
    InputBinding neg_binding;
} Axis1DDesc;

typedef struct Axis2DDesc {
    StringId axis_id;
    InputBinding pos_x;
    InputBinding neg_x;
    InputBinding pos_y;
    InputBinding neg_y;
} Axis2DDesc;

typedef struct Axis3DDesc {
    StringId axis_id;
    InputBinding pos_x;
    InputBinding neg_x;
    InputBinding pos_y;
    InputBinding neg_y;
    InputBinding pos_z;
    InputBinding neg_z;
} Axis3DDesc;

typedef struct InputActionMap InputActionMap;

typedef struct InputActionDesc {
    StringId action_id;
    InputBinding bindings[INPUT_MAX_BINDINGS_PER_ACTION];
    size_t binding_count;
} InputActionDesc;

ENGINE_NODISCARD EngineResult input_action_map_find_action(const InputActionMap *map, StringView name, InputActionDesc *out_action);
ENGINE_NODISCARD EngineResult input_action_map_rebind_action(InputActionMap *map, StringView name, const InputBinding *binding);

ENGINE_NODISCARD EngineResult input_action_map_create(
    Allocator *allocator,
    InputActionMap **out_map);

ENGINE_NODISCARD Allocator *input_action_map_get_allocator(
    const InputActionMap *map);

ENGINE_NODISCARD EngineResult input_action_map_destroy(
    InputActionMap *map);

ENGINE_NODISCARD EngineResult input_action_map_bind_action(
    InputActionMap *map,
    StringView action_name,
    const InputBinding *binding,
    StringId *out_action_id);

ENGINE_NODISCARD EngineResult input_action_map_bind_axis_1d(
    InputActionMap *map,
    StringView axis_name,
    const Axis1DDesc *desc,
    StringId *out_axis_id);

ENGINE_NODISCARD EngineResult input_action_map_bind_axis_2d(
    InputActionMap *map,
    StringView axis_name,
    const Axis2DDesc *desc,
    StringId *out_axis_id);

ENGINE_NODISCARD EngineResult input_action_map_bind_axis_3d(
    InputActionMap *map,
    StringView axis_name,
    const Axis3DDesc *desc,
    StringId *out_axis_id);

bool input_action_map_is_action_down(
    const InputActionMap *map,
    const InputDeviceState *state,
    StringId action_id);

bool input_action_map_is_action_pressed(
    const InputActionMap *map,
    const InputDeviceState *state,
    StringId action_id);

bool input_action_map_is_action_released(
    const InputActionMap *map,
    const InputDeviceState *state,
    StringId action_id);

float input_action_map_evaluate_axis_1d(
    const InputActionMap *map,
    const InputDeviceState *state,
    StringId axis_id);

void input_action_map_evaluate_axis_2d(
    const InputActionMap *map, const InputDeviceState *state, StringId axis_id, Vec3 *out_value);

void input_action_map_evaluate_axis_3d(
    const InputActionMap *map, const InputDeviceState *state, StringId axis_id, Vec3 *out_value);

#endif
