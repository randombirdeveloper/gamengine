#ifndef INPUT_INPUT_DEVICE_STATE_H
#define INPUT_INPUT_DEVICE_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "input/input_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

typedef struct InputGamepadState {
    bool connected;
    uint8_t current_buttons[INPUT_GAMEPAD_BUTTON_COUNT];
    uint8_t previous_buttons[INPUT_GAMEPAD_BUTTON_COUNT];
    uint8_t pressed_buttons[INPUT_GAMEPAD_BUTTON_COUNT];
    uint8_t released_buttons[INPUT_GAMEPAD_BUTTON_COUNT];
    float raw_axes[INPUT_GAMEPAD_AXIS_COUNT];
    float filtered_axes[INPUT_GAMEPAD_AXIS_COUNT];
} InputGamepadState;

typedef struct InputDeviceState {
    uint8_t current_keys[PLATFORM_SCANCODE_COUNT];
    uint8_t previous_keys[PLATFORM_SCANCODE_COUNT];
    uint8_t pressed_keys[PLATFORM_SCANCODE_COUNT];
    uint8_t released_keys[PLATFORM_SCANCODE_COUNT];
    float mouse_x;
    float mouse_y;
    float mouse_dx;
    float mouse_dy;
    float mouse_wheel_x;
    float mouse_wheel_y;
    uint8_t current_mouse_buttons[INPUT_MOUSE_BUTTON_COUNT];
    uint8_t previous_mouse_buttons[INPUT_MOUSE_BUTTON_COUNT];
    uint8_t pressed_mouse_buttons[INPUT_MOUSE_BUTTON_COUNT];
    uint8_t released_mouse_buttons[INPUT_MOUSE_BUTTON_COUNT];
    InputGamepadState gamepads[INPUT_MAX_GAMEPADS];
    float stick_deadzone;
    float trigger_threshold;
} InputDeviceState;

ENGINE_NODISCARD EngineResult input_device_state_init(
    InputDeviceState *state,
    float stick_deadzone,
    float trigger_threshold);

void input_device_state_new_frame(InputDeviceState *state);

void input_device_state_consume_step(InputDeviceState *state);

void input_device_state_process_event(
    InputDeviceState *state,
    const PlatformEvent *event);

void input_device_state_clear_all(InputDeviceState *state);

bool input_device_is_key_down(
    const InputDeviceState *state,
    PlatformScancode scancode);

bool input_device_is_key_pressed(
    const InputDeviceState *state,
    PlatformScancode scancode);

bool input_device_is_key_released(
    const InputDeviceState *state,
    PlatformScancode scancode);

bool input_device_is_mouse_down(
    const InputDeviceState *state,
    PlatformMouseButton button);

bool input_device_is_mouse_pressed(
    const InputDeviceState *state,
    PlatformMouseButton button);

bool input_device_is_mouse_released(
    const InputDeviceState *state,
    PlatformMouseButton button);

void input_device_get_mouse_position(
    const InputDeviceState *state,
    float *out_x,
    float *out_y);

void input_device_get_mouse_delta(
    const InputDeviceState *state,
    float *out_dx,
    float *out_dy);

void input_device_get_mouse_wheel(
    const InputDeviceState *state,
    float *out_wx,
    float *out_wy);

bool input_device_is_gamepad_connected(
    const InputDeviceState *state,
    uint32_t slot);

bool input_device_is_gamepad_button_down(
    const InputDeviceState *state,
    uint32_t slot,
    PlatformGamepadButton button);

bool input_device_is_gamepad_button_pressed(
    const InputDeviceState *state,
    uint32_t slot,
    PlatformGamepadButton button);

bool input_device_is_gamepad_button_released(
    const InputDeviceState *state,
    uint32_t slot,
    PlatformGamepadButton button);

float input_device_get_gamepad_axis(
    const InputDeviceState *state,
    uint32_t slot,
    PlatformGamepadAxis axis);

#endif
