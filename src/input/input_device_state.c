#include "input/input_device_state.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "input/input_defs.h"

static void apply_radial_deadzone(float raw_x, float raw_y, float deadzone, float *out_x, float *out_y)
{
    float mag = sqrtf(raw_x * raw_x + raw_y * raw_y);
    if (mag <= deadzone || mag <= INPUT_AXIS_ZERO) {
        *out_x = INPUT_AXIS_ZERO;
        *out_y = INPUT_AXIS_ZERO;
        return;
    }
    float norm_factor = (mag - deadzone) / (INPUT_AXIS_MAX - deadzone);
    if (norm_factor > INPUT_AXIS_MAX) { norm_factor = INPUT_AXIS_MAX; }
    *out_x = (raw_x / mag) * norm_factor;
    *out_y = (raw_y / mag) * norm_factor;
}

static void update_gamepad_axes(InputGamepadState *pad, float deadzone, float trigger_thresh)
{
    apply_radial_deadzone(pad->raw_axes[PLATFORM_GAMEPAD_AXIS_LEFT_X], pad->raw_axes[PLATFORM_GAMEPAD_AXIS_LEFT_Y], deadzone, &pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_LEFT_X], &pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_LEFT_Y]);
    apply_radial_deadzone(pad->raw_axes[PLATFORM_GAMEPAD_AXIS_RIGHT_X], pad->raw_axes[PLATFORM_GAMEPAD_AXIS_RIGHT_Y], deadzone, &pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_RIGHT_X], &pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_RIGHT_Y]);
    pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_LEFT] = (pad->raw_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_LEFT] >= trigger_thresh) ? pad->raw_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_LEFT] : INPUT_AXIS_ZERO;
    pad->filtered_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_RIGHT] = (pad->raw_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_RIGHT] >= trigger_thresh) ? pad->raw_axes[PLATFORM_GAMEPAD_AXIS_TRIGGER_RIGHT] : INPUT_AXIS_ZERO;
}

EngineResult input_device_state_init(InputDeviceState *state, float stick_deadzone, float trigger_threshold)
{
    if (state == NULL || stick_deadzone < INPUT_AXIS_ZERO || trigger_threshold < INPUT_AXIS_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *state = (InputDeviceState)CORE_ZERO_INIT;
    state->stick_deadzone = stick_deadzone;
    state->trigger_threshold = trigger_threshold;
    return ENGINE_RESULT_OK;
}

void input_device_state_consume_step(InputDeviceState *state)
{
    if (state == NULL) { return; }
    memcpy(state->previous_keys, state->current_keys, sizeof(state->previous_keys));
    memcpy(state->previous_mouse_buttons, state->current_mouse_buttons, sizeof(state->previous_mouse_buttons));
    memset(state->pressed_keys, (int)BYTE_ZERO, sizeof(state->pressed_keys));
    memset(state->released_keys, (int)BYTE_ZERO, sizeof(state->released_keys));
    memset(state->pressed_mouse_buttons, (int)BYTE_ZERO, sizeof(state->pressed_mouse_buttons));
    memset(state->released_mouse_buttons, (int)BYTE_ZERO, sizeof(state->released_mouse_buttons));
    state->mouse_dx = INPUT_AXIS_ZERO;
    state->mouse_dy = INPUT_AXIS_ZERO;
    state->mouse_wheel_x = INPUT_AXIS_ZERO;
    state->mouse_wheel_y = INPUT_AXIS_ZERO;
    for (size_t idx = INDEX_FIRST; idx < INPUT_MAX_GAMEPADS; idx += INDEX_STEP) {
        memcpy(state->gamepads[idx].previous_buttons, state->gamepads[idx].current_buttons, sizeof(state->gamepads[idx].previous_buttons));
        memset(state->gamepads[idx].pressed_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].pressed_buttons));
        memset(state->gamepads[idx].released_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].released_buttons));
    }
}

void input_device_state_new_frame(InputDeviceState *state)
{
    input_device_state_consume_step(state);
}

void input_device_state_process_event(InputDeviceState *state, const PlatformEvent *event)
{
    if (state == NULL || event == NULL) { return; }
    if (event->type == PLATFORM_EVENT_KEY_DOWN || event->type == PLATFORM_EVENT_KEY_UP) {
        size_t sc = (size_t)event->data.key.scancode;
        if (sc < (size_t)PLATFORM_SCANCODE_COUNT) {
            if (event->type == PLATFORM_EVENT_KEY_DOWN) {
                state->current_keys[sc] = INPUT_KEY_STATE_DOWN;
                state->pressed_keys[sc] = INPUT_KEY_STATE_DOWN;
            } else {
                state->current_keys[sc] = INPUT_KEY_STATE_UP;
                state->released_keys[sc] = INPUT_KEY_STATE_DOWN;
            }
        }
    } else if (event->type == PLATFORM_EVENT_MOUSE_MOTION) {
        state->mouse_x = event->data.mouse_motion.x;
        state->mouse_y = event->data.mouse_motion.y;
        state->mouse_dx += event->data.mouse_motion.dx;
        state->mouse_dy += event->data.mouse_motion.dy;
    } else if (event->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN || event->type == PLATFORM_EVENT_MOUSE_BUTTON_UP) {
        size_t btn = (size_t)event->data.mouse_button.button;
        if (btn < INPUT_MOUSE_BUTTON_COUNT) {
            if (event->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN) {
                state->current_mouse_buttons[btn] = INPUT_KEY_STATE_DOWN;
                state->pressed_mouse_buttons[btn] = INPUT_KEY_STATE_DOWN;
            } else {
                state->current_mouse_buttons[btn] = INPUT_KEY_STATE_UP;
                state->released_mouse_buttons[btn] = INPUT_KEY_STATE_DOWN;
            }
            state->mouse_x = event->data.mouse_button.x;
            state->mouse_y = event->data.mouse_button.y;
        }
    } else if (event->type == PLATFORM_EVENT_MOUSE_WHEEL) {
        state->mouse_wheel_x += event->data.mouse_wheel.wheel_x;
        state->mouse_wheel_y += event->data.mouse_wheel.wheel_y;
    } else if (event->type == PLATFORM_EVENT_GAMEPAD_ADDED || event->type == PLATFORM_EVENT_GAMEPAD_REMOVED) {
        uint32_t slot = event->data.gamepad.slot;
        if (slot < (uint32_t)INPUT_MAX_GAMEPADS) { state->gamepads[slot].connected = (event->type == PLATFORM_EVENT_GAMEPAD_ADDED); }
    } else if (event->type == PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN || event->type == PLATFORM_EVENT_GAMEPAD_BUTTON_UP) {
        uint32_t slot = event->data.gamepad.slot;
        size_t btn = (size_t)event->data.gamepad.button;
        if (slot < (uint32_t)INPUT_MAX_GAMEPADS && btn < INPUT_GAMEPAD_BUTTON_COUNT) {
            if (event->type == PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN) {
                state->gamepads[slot].current_buttons[btn] = INPUT_KEY_STATE_DOWN;
                state->gamepads[slot].pressed_buttons[btn] = INPUT_KEY_STATE_DOWN;
            } else {
                state->gamepads[slot].current_buttons[btn] = INPUT_KEY_STATE_UP;
                state->gamepads[slot].released_buttons[btn] = INPUT_KEY_STATE_DOWN;
            }
        }
    } else if (event->type == PLATFORM_EVENT_GAMEPAD_AXIS_MOTION) {
        uint32_t slot = event->data.gamepad.slot;
        size_t ax = (size_t)event->data.gamepad.axis;
        if (slot < (uint32_t)INPUT_MAX_GAMEPADS && ax < INPUT_GAMEPAD_AXIS_COUNT) {
            state->gamepads[slot].raw_axes[ax] = event->data.gamepad.axis_value;
            update_gamepad_axes(&state->gamepads[slot], state->stick_deadzone, state->trigger_threshold);
        }
    } else if (event->type == PLATFORM_EVENT_WINDOW_FOCUS_LOST) {
        input_device_state_clear_all(state);
    }
}

void input_device_state_clear_all(InputDeviceState *state)
{
    if (state == NULL) { return; }
    memset(state->current_keys, (int)BYTE_ZERO, sizeof(state->current_keys));
    memset(state->previous_keys, (int)BYTE_ZERO, sizeof(state->previous_keys));
    memset(state->pressed_keys, (int)BYTE_ZERO, sizeof(state->pressed_keys));
    memset(state->released_keys, (int)BYTE_ZERO, sizeof(state->released_keys));
    memset(state->current_mouse_buttons, (int)BYTE_ZERO, sizeof(state->current_mouse_buttons));
    memset(state->previous_mouse_buttons, (int)BYTE_ZERO, sizeof(state->previous_mouse_buttons));
    memset(state->pressed_mouse_buttons, (int)BYTE_ZERO, sizeof(state->pressed_mouse_buttons));
    memset(state->released_mouse_buttons, (int)BYTE_ZERO, sizeof(state->released_mouse_buttons));
    state->mouse_dx = INPUT_AXIS_ZERO;
    state->mouse_dy = INPUT_AXIS_ZERO;
    state->mouse_wheel_x = INPUT_AXIS_ZERO;
    state->mouse_wheel_y = INPUT_AXIS_ZERO;
    for (size_t idx = INDEX_FIRST; idx < INPUT_MAX_GAMEPADS; idx += INDEX_STEP) {
        memset(state->gamepads[idx].current_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].current_buttons));
        memset(state->gamepads[idx].previous_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].previous_buttons));
        memset(state->gamepads[idx].pressed_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].pressed_buttons));
        memset(state->gamepads[idx].released_buttons, (int)BYTE_ZERO, sizeof(state->gamepads[idx].released_buttons));
        memset(state->gamepads[idx].raw_axes, (int)BYTE_ZERO, sizeof(state->gamepads[idx].raw_axes));
        memset(state->gamepads[idx].filtered_axes, (int)BYTE_ZERO, sizeof(state->gamepads[idx].filtered_axes));
    }
}

bool input_device_is_key_down(const InputDeviceState *state, PlatformScancode scancode)
{
    size_t sc = (size_t)scancode;
    return (state != NULL && sc < (size_t)PLATFORM_SCANCODE_COUNT) ? (state->current_keys[sc] == INPUT_KEY_STATE_DOWN) : false;
}

bool input_device_is_key_pressed(const InputDeviceState *state, PlatformScancode scancode)
{
    size_t sc = (size_t)scancode;
    return (state != NULL && sc < (size_t)PLATFORM_SCANCODE_COUNT) ? (state->pressed_keys[sc] == INPUT_KEY_STATE_DOWN || (state->current_keys[sc] == INPUT_KEY_STATE_DOWN && state->previous_keys[sc] == INPUT_KEY_STATE_UP)) : false;
}

bool input_device_is_key_released(const InputDeviceState *state, PlatformScancode scancode)
{
    size_t sc = (size_t)scancode;
    return (state != NULL && sc < (size_t)PLATFORM_SCANCODE_COUNT) ? (state->released_keys[sc] == INPUT_KEY_STATE_DOWN || (state->current_keys[sc] == INPUT_KEY_STATE_UP && state->previous_keys[sc] == INPUT_KEY_STATE_DOWN)) : false;
}

bool input_device_is_mouse_down(const InputDeviceState *state, PlatformMouseButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && btn < INPUT_MOUSE_BUTTON_COUNT) ? (state->current_mouse_buttons[btn] == INPUT_KEY_STATE_DOWN) : false;
}

bool input_device_is_mouse_pressed(const InputDeviceState *state, PlatformMouseButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && btn < INPUT_MOUSE_BUTTON_COUNT) ? (state->pressed_mouse_buttons[btn] == INPUT_KEY_STATE_DOWN || (state->current_mouse_buttons[btn] == INPUT_KEY_STATE_DOWN && state->previous_mouse_buttons[btn] == INPUT_KEY_STATE_UP)) : false;
}

bool input_device_is_mouse_released(const InputDeviceState *state, PlatformMouseButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && btn < INPUT_MOUSE_BUTTON_COUNT) ? (state->released_mouse_buttons[btn] == INPUT_KEY_STATE_DOWN || (state->current_mouse_buttons[btn] == INPUT_KEY_STATE_UP && state->previous_mouse_buttons[btn] == INPUT_KEY_STATE_DOWN)) : false;
}

void input_device_get_mouse_position(const InputDeviceState *state, float *out_x, float *out_y)
{
    if (state != NULL && out_x != NULL && out_y != NULL) { *out_x = state->mouse_x; *out_y = state->mouse_y; }
}

void input_device_get_mouse_delta(const InputDeviceState *state, float *out_dx, float *out_dy)
{
    if (state != NULL && out_dx != NULL && out_dy != NULL) { *out_dx = state->mouse_dx; *out_dy = state->mouse_dy; }
}

void input_device_get_mouse_wheel(const InputDeviceState *state, float *out_wx, float *out_wy)
{
    if (state != NULL && out_wx != NULL && out_wy != NULL) { *out_wx = state->mouse_wheel_x; *out_wy = state->mouse_wheel_y; }
}

bool input_device_is_gamepad_connected(const InputDeviceState *state, uint32_t slot)
{
    return (state != NULL && slot < (uint32_t)INPUT_MAX_GAMEPADS) ? state->gamepads[slot].connected : false;
}

bool input_device_is_gamepad_button_down(const InputDeviceState *state, uint32_t slot, PlatformGamepadButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && slot < (uint32_t)INPUT_MAX_GAMEPADS && btn < INPUT_GAMEPAD_BUTTON_COUNT) ? (state->gamepads[slot].current_buttons[btn] == INPUT_KEY_STATE_DOWN) : false;
}

bool input_device_is_gamepad_button_pressed(const InputDeviceState *state, uint32_t slot, PlatformGamepadButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && slot < (uint32_t)INPUT_MAX_GAMEPADS && btn < INPUT_GAMEPAD_BUTTON_COUNT) ? (state->gamepads[slot].pressed_buttons[btn] == INPUT_KEY_STATE_DOWN || (state->gamepads[slot].current_buttons[btn] == INPUT_KEY_STATE_DOWN && state->gamepads[slot].previous_buttons[btn] == INPUT_KEY_STATE_UP)) : false;
}

bool input_device_is_gamepad_button_released(const InputDeviceState *state, uint32_t slot, PlatformGamepadButton button)
{
    size_t btn = (size_t)button;
    return (state != NULL && slot < (uint32_t)INPUT_MAX_GAMEPADS && btn < INPUT_GAMEPAD_BUTTON_COUNT) ? (state->gamepads[slot].released_buttons[btn] == INPUT_KEY_STATE_DOWN || (state->gamepads[slot].current_buttons[btn] == INPUT_KEY_STATE_UP && state->gamepads[slot].previous_buttons[btn] == INPUT_KEY_STATE_DOWN)) : false;
}

float input_device_get_gamepad_axis(const InputDeviceState *state, uint32_t slot, PlatformGamepadAxis axis)
{
    size_t ax = (size_t)axis;
    return (state != NULL && slot < (uint32_t)INPUT_MAX_GAMEPADS && ax < INPUT_GAMEPAD_AXIS_COUNT) ? state->gamepads[slot].filtered_axes[ax] : INPUT_AXIS_ZERO;
}
