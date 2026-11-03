#ifndef INPUT_INPUT_BINDING_STATE_H
#define INPUT_INPUT_BINDING_STATE_H

#include "input/input_action_map.h"

float input_binding_state_value(const InputDeviceState *state, const InputBinding *binding);
bool input_binding_state_down(const InputDeviceState *state, const InputBinding *binding);
bool input_binding_state_pressed(const InputDeviceState *state, const InputBinding *binding);
bool input_binding_state_released(const InputDeviceState *state, const InputBinding *binding);
bool input_binding_state_valid(const InputBinding *binding);

Vec3 input_binding_state_axis(const InputDeviceState *state, const Axis3DDesc *axis);

#endif
