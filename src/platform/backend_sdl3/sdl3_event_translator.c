#include "platform/backend_sdl3/sdl3_event_translator.h"
#include <string.h>
#include "core/core_defs.h"
#include "platform/platform_defs.h"

PlatformScancode sdl3_event_translate_scancode(SDL_Scancode sdl_scancode)
{
    if (sdl_scancode >= SDL_SCANCODE_A && sdl_scancode <= SDL_SCANCODE_Z) {
        return (PlatformScancode)(PLATFORM_SCANCODE_A + (sdl_scancode - SDL_SCANCODE_A));
    }
    if (sdl_scancode >= SDL_SCANCODE_1 && sdl_scancode <= SDL_SCANCODE_9) {
        return (PlatformScancode)(PLATFORM_SCANCODE_1 + (sdl_scancode - SDL_SCANCODE_1));
    }
    if (sdl_scancode == SDL_SCANCODE_0) {
        return PLATFORM_SCANCODE_0;
    }
    switch (sdl_scancode) {
        case SDL_SCANCODE_RETURN: return PLATFORM_SCANCODE_RETURN;
        case SDL_SCANCODE_ESCAPE: return PLATFORM_SCANCODE_ESCAPE;
        case SDL_SCANCODE_BACKSPACE: return PLATFORM_SCANCODE_BACKSPACE;
        case SDL_SCANCODE_TAB: return PLATFORM_SCANCODE_TAB;
        case SDL_SCANCODE_SPACE: return PLATFORM_SCANCODE_SPACE;
        case SDL_SCANCODE_MINUS: return PLATFORM_SCANCODE_MINUS;
        case SDL_SCANCODE_EQUALS: return PLATFORM_SCANCODE_EQUALS;
        case SDL_SCANCODE_LEFTBRACKET: return PLATFORM_SCANCODE_LEFTBRACKET;
        case SDL_SCANCODE_RIGHTBRACKET: return PLATFORM_SCANCODE_RIGHTBRACKET;
        case SDL_SCANCODE_BACKSLASH: return PLATFORM_SCANCODE_BACKSLASH;
        case SDL_SCANCODE_SEMICOLON: return PLATFORM_SCANCODE_SEMICOLON;
        case SDL_SCANCODE_APOSTROPHE: return PLATFORM_SCANCODE_APOSTROPHE;
        case SDL_SCANCODE_GRAVE: return PLATFORM_SCANCODE_GRAVE;
        case SDL_SCANCODE_COMMA: return PLATFORM_SCANCODE_COMMA;
        case SDL_SCANCODE_PERIOD: return PLATFORM_SCANCODE_PERIOD;
        case SDL_SCANCODE_SLASH: return PLATFORM_SCANCODE_SLASH;
        case SDL_SCANCODE_CAPSLOCK: return PLATFORM_SCANCODE_CAPSLOCK;
        case SDL_SCANCODE_F1: return PLATFORM_SCANCODE_F1;
        case SDL_SCANCODE_F2: return PLATFORM_SCANCODE_F2;
        case SDL_SCANCODE_F3: return PLATFORM_SCANCODE_F3;
        case SDL_SCANCODE_F4: return PLATFORM_SCANCODE_F4;
        case SDL_SCANCODE_F5: return PLATFORM_SCANCODE_F5;
        case SDL_SCANCODE_F6: return PLATFORM_SCANCODE_F6;
        case SDL_SCANCODE_F7: return PLATFORM_SCANCODE_F7;
        case SDL_SCANCODE_F8: return PLATFORM_SCANCODE_F8;
        case SDL_SCANCODE_F9: return PLATFORM_SCANCODE_F9;
        case SDL_SCANCODE_F10: return PLATFORM_SCANCODE_F10;
        case SDL_SCANCODE_F11: return PLATFORM_SCANCODE_F11;
        case SDL_SCANCODE_F12: return PLATFORM_SCANCODE_F12;
        case SDL_SCANCODE_PRINTSCREEN: return PLATFORM_SCANCODE_PRINTSCREEN;
        case SDL_SCANCODE_SCROLLLOCK: return PLATFORM_SCANCODE_SCROLLLOCK;
        case SDL_SCANCODE_PAUSE: return PLATFORM_SCANCODE_PAUSE;
        case SDL_SCANCODE_INSERT: return PLATFORM_SCANCODE_INSERT;
        case SDL_SCANCODE_HOME: return PLATFORM_SCANCODE_HOME;
        case SDL_SCANCODE_PAGEUP: return PLATFORM_SCANCODE_PAGEUP;
        case SDL_SCANCODE_DELETE: return PLATFORM_SCANCODE_DELETE;
        case SDL_SCANCODE_END: return PLATFORM_SCANCODE_END;
        case SDL_SCANCODE_PAGEDOWN: return PLATFORM_SCANCODE_PAGEDOWN;
        case SDL_SCANCODE_RIGHT: return PLATFORM_SCANCODE_RIGHT;
        case SDL_SCANCODE_LEFT: return PLATFORM_SCANCODE_LEFT;
        case SDL_SCANCODE_DOWN: return PLATFORM_SCANCODE_DOWN;
        case SDL_SCANCODE_UP: return PLATFORM_SCANCODE_UP;
        case SDL_SCANCODE_LCTRL: return PLATFORM_SCANCODE_LCTRL;
        case SDL_SCANCODE_LSHIFT: return PLATFORM_SCANCODE_LSHIFT;
        case SDL_SCANCODE_LALT: return PLATFORM_SCANCODE_LALT;
        case SDL_SCANCODE_LGUI: return PLATFORM_SCANCODE_LGUI;
        case SDL_SCANCODE_RCTRL: return PLATFORM_SCANCODE_RCTRL;
        case SDL_SCANCODE_RSHIFT: return PLATFORM_SCANCODE_RSHIFT;
        case SDL_SCANCODE_RALT: return PLATFORM_SCANCODE_RALT;
        case SDL_SCANCODE_RGUI: return PLATFORM_SCANCODE_RGUI;
        default: return PLATFORM_SCANCODE_UNKNOWN;
    }
}

static PlatformMouseButton translate_mouse_button(Uint8 button)
{
    switch (button) {
        case SDL_BUTTON_LEFT: return PLATFORM_MOUSE_BUTTON_LEFT;
        case SDL_BUTTON_MIDDLE: return PLATFORM_MOUSE_BUTTON_MIDDLE;
        case SDL_BUTTON_RIGHT: return PLATFORM_MOUSE_BUTTON_RIGHT;
        case SDL_BUTTON_X1: return PLATFORM_MOUSE_BUTTON_X1;
        case SDL_BUTTON_X2: return PLATFORM_MOUSE_BUTTON_X2;
        default: return PLATFORM_MOUSE_BUTTON_NONE;
    }
}

static bool translate_window_event(const SDL_Event *ev, PlatformEvent *out_ev)
{
    switch (ev->type) {
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            out_ev->type = PLATFORM_EVENT_WINDOW_CLOSE;
            return true;
        case SDL_EVENT_WINDOW_RESIZED:
            out_ev->type = PLATFORM_EVENT_WINDOW_RESIZED;
            out_ev->data.window.width = (uint32_t)ev->window.data1;
            out_ev->data.window.height = (uint32_t)ev->window.data2;
            return true;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            out_ev->type = PLATFORM_EVENT_WINDOW_FOCUS_GAINED;
            return true;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            out_ev->type = PLATFORM_EVENT_WINDOW_FOCUS_LOST;
            return true;
        case SDL_EVENT_WINDOW_MINIMIZED:
            out_ev->type = PLATFORM_EVENT_WINDOW_MINIMIZED;
            return true;
        case SDL_EVENT_WINDOW_RESTORED:
            out_ev->type = PLATFORM_EVENT_WINDOW_RESTORED;
            return true;
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            out_ev->type = PLATFORM_EVENT_WINDOW_DPI_CHANGED;
            return true;
        default:
            return false;
    }
}

static bool translate_input_event(const SDL_Event *ev, PlatformEvent *out_ev)
{
    if (ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_KEY_UP) {
        out_ev->type = (ev->type == SDL_EVENT_KEY_DOWN) ? PLATFORM_EVENT_KEY_DOWN : PLATFORM_EVENT_KEY_UP;
        out_ev->data.key.scancode = sdl3_event_translate_scancode(ev->key.scancode);
        out_ev->data.key.modifiers = (uint16_t)ev->key.mod;
        out_ev->data.key.is_repeat = ev->key.repeat;
        return true;
    }
    if (ev->type == SDL_EVENT_TEXT_INPUT && ev->text.text != NULL) {
        size_t len = strlen(ev->text.text);
        if (len >= sizeof(out_ev->data.text.text_utf8)) {
            len = sizeof(out_ev->data.text.text_utf8) - SIZE_ONE;
        }
        out_ev->type = PLATFORM_EVENT_TEXT_INPUT;
        memcpy(out_ev->data.text.text_utf8, ev->text.text, len);
        out_ev->data.text.text_utf8[len] = CHAR_NULL_TERMINATOR;
        out_ev->data.text.length_bytes = len;
        return true;
    }
    if (ev->type == SDL_EVENT_MOUSE_MOTION) {
        out_ev->type = PLATFORM_EVENT_MOUSE_MOTION;
        out_ev->data.mouse_motion.x = ev->motion.x;
        out_ev->data.mouse_motion.y = ev->motion.y;
        out_ev->data.mouse_motion.dx = ev->motion.xrel;
        out_ev->data.mouse_motion.dy = ev->motion.yrel;
        return true;
    }
    if (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        out_ev->type = (ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                           ? PLATFORM_EVENT_MOUSE_BUTTON_DOWN
                           : PLATFORM_EVENT_MOUSE_BUTTON_UP;
        out_ev->data.mouse_button.button = translate_mouse_button(ev->button.button);
        out_ev->data.mouse_button.x = ev->button.x;
        out_ev->data.mouse_button.y = ev->button.y;
        out_ev->data.mouse_button.clicks = ev->button.clicks;
        return true;
    }
    if (ev->type == SDL_EVENT_MOUSE_WHEEL) {
        out_ev->type = PLATFORM_EVENT_MOUSE_WHEEL;
        out_ev->data.mouse_wheel.wheel_x = ev->wheel.x;
        out_ev->data.mouse_wheel.wheel_y = ev->wheel.y;
        return true;
    }
    return false;
}

static bool translate_gamepad_event(const SDL_Event *ev, PlatformEvent *out_ev)
{
    if (ev->type == SDL_EVENT_GAMEPAD_ADDED) {
        out_ev->type = PLATFORM_EVENT_GAMEPAD_ADDED;
        out_ev->data.gamepad.slot = (uint32_t)ev->gdevice.which;
        return true;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_REMOVED) {
        out_ev->type = PLATFORM_EVENT_GAMEPAD_REMOVED;
        out_ev->data.gamepad.slot = (uint32_t)ev->gdevice.which;
        return true;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || ev->type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
        out_ev->type = (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                           ? PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN
                           : PLATFORM_EVENT_GAMEPAD_BUTTON_UP;
        out_ev->data.gamepad.slot = (uint32_t)ev->gbutton.which;
        out_ev->data.gamepad.button = (PlatformGamepadButton)ev->gbutton.button;
        return true;
    }
    if (ev->type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
        out_ev->type = PLATFORM_EVENT_GAMEPAD_AXIS_MOTION;
        out_ev->data.gamepad.slot = (uint32_t)ev->gaxis.which;
        out_ev->data.gamepad.axis = (PlatformGamepadAxis)ev->gaxis.axis;
        out_ev->data.gamepad.axis_value = (float)ev->gaxis.value / (float)INT16_MAX;
        return true;
    }
    return false;
}

bool sdl3_event_translate(const SDL_Event *sdl_event, PlatformEvent *out_platform_event)
{
    if (sdl_event == NULL || out_platform_event == NULL) {
        return false;
    }
    *out_platform_event = (PlatformEvent)CORE_ZERO_INIT;
    out_platform_event->timestamp_ticks = sdl_event->common.timestamp;
    if (translate_window_event(sdl_event, out_platform_event)) {
        return true;
    }
    if (translate_input_event(sdl_event, out_platform_event)) {
        return true;
    }
    return translate_gamepad_event(sdl_event, out_platform_event);
}
