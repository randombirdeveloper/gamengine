#include "input/input_binding_state.h"
#include <math.h>
#include "core/core_defs.h"

bool input_binding_state_valid(const InputBinding *binding)
{
    if (binding == NULL || !isfinite(binding->scale) || fabsf(binding->scale) > INPUT_AXIS_MAX) { return false; }
    if (binding->type == INPUT_BINDING_KEY) {
        return binding->code > PLATFORM_SCANCODE_UNKNOWN && binding->code < PLATFORM_SCANCODE_COUNT;
    }
    if (binding->type == INPUT_BINDING_MOUSE_BUTTON) {
        return binding->code > PLATFORM_MOUSE_BUTTON_NONE && binding->code < PLATFORM_MOUSE_BUTTON_COUNT;
    }
    if (binding->device_slot >= INPUT_MAX_GAMEPADS) { return false; }
    if (binding->type == INPUT_BINDING_GAMEPAD_BUTTON) { return binding->code < PLATFORM_GAMEPAD_BUTTON_COUNT; }
    return binding->type == INPUT_BINDING_GAMEPAD_AXIS && binding->code < PLATFORM_GAMEPAD_AXIS_COUNT;
}

float input_binding_state_value(const InputDeviceState *state, const InputBinding *binding)
{
    if (state == NULL || binding == NULL) { return INPUT_AXIS_ZERO; }
    if (binding->type == INPUT_BINDING_KEY) {
        return input_device_is_key_down(state, (PlatformScancode)binding->code) ? binding->scale : INPUT_AXIS_ZERO;
    }
    if (binding->type == INPUT_BINDING_MOUSE_BUTTON) {
        return input_device_is_mouse_down(state, (PlatformMouseButton)binding->code) ? binding->scale : INPUT_AXIS_ZERO;
    }
    if (binding->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_down(state, binding->device_slot, (PlatformGamepadButton)binding->code)
                   ? binding->scale
                   : INPUT_AXIS_ZERO;
    }
    if (binding->type == INPUT_BINDING_GAMEPAD_AXIS) {
        return input_device_get_gamepad_axis(state, binding->device_slot, (PlatformGamepadAxis)binding->code) * binding->scale;
    }
    return INPUT_AXIS_ZERO;
}

bool input_binding_state_down(const InputDeviceState *state, const InputBinding *binding)
{
    if (state == NULL || binding == NULL) { return false; }
    if (binding->type == INPUT_BINDING_KEY) { return input_device_is_key_down(state, (PlatformScancode)binding->code); }
    if (binding->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_down(state, (PlatformMouseButton)binding->code); }
    if (binding->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_down(state, binding->device_slot, (PlatformGamepadButton)binding->code);
    }
    if (binding->type == INPUT_BINDING_GAMEPAD_AXIS) {
        return fabsf(input_device_get_gamepad_axis(state, binding->device_slot, (PlatformGamepadAxis)binding->code)) >
               INPUT_DEADZONE_RADIAL_DEFAULT;
    }
    return false;
}

bool input_binding_state_pressed(const InputDeviceState *state, const InputBinding *binding)
{
    if (state == NULL || binding == NULL) { return false; }
    if (binding->type == INPUT_BINDING_KEY) { return input_device_is_key_pressed(state, (PlatformScancode)binding->code); }
    if (binding->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_pressed(state, (PlatformMouseButton)binding->code); }
    if (binding->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_pressed(state, binding->device_slot, (PlatformGamepadButton)binding->code);
    }
    return false;
}

bool input_binding_state_released(const InputDeviceState *state, const InputBinding *binding)
{
    if (state == NULL || binding == NULL) { return false; }
    if (binding->type == INPUT_BINDING_KEY) { return input_device_is_key_released(state, (PlatformScancode)binding->code); }
    if (binding->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_released(state, (PlatformMouseButton)binding->code); }
    if (binding->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_released(state, binding->device_slot, (PlatformGamepadButton)binding->code);
    }
    return false;
}

Vec3 input_binding_state_axis(const InputDeviceState *state, const Axis3DDesc *axis)
{
    Vec3 value = {0};
    if (state == NULL || axis == NULL) { return value; }
    value.x = input_binding_state_value(state, &axis->pos_x) - input_binding_state_value(state, &axis->neg_x);
    value.y = input_binding_state_value(state, &axis->pos_y) - input_binding_state_value(state, &axis->neg_y);
    value.z = input_binding_state_value(state, &axis->pos_z) - input_binding_state_value(state, &axis->neg_z);
    float length = sqrtf(value.x * value.x + value.y * value.y + value.z * value.z);
    if (length > INPUT_AXIS_MAX) {
        value.x /= length;
        value.y /= length;
        value.z /= length;
    }
    return value;
}
