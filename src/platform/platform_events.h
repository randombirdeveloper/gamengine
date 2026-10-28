#ifndef PLATFORM_PLATFORM_EVENTS_H
#define PLATFORM_PLATFORM_EVENTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/string_view.h"
#include "platform/platform_defs.h"

typedef struct PlatformEventWindow {
    uint32_t width;
    uint32_t height;
    float dpi_scale;
} PlatformEventWindow;

typedef struct PlatformEventKey {
    PlatformScancode scancode;
    uint16_t modifiers;
    bool is_repeat;
} PlatformEventKey;

typedef struct PlatformEventText {
    char text_utf8[PLATFORM_MAX_TEXT_INPUT_BYTES];
    size_t length_bytes;
} PlatformEventText;

typedef struct PlatformEventMouseMotion {
    float x;
    float y;
    float dx;
    float dy;
} PlatformEventMouseMotion;

typedef struct PlatformEventMouseButton {
    PlatformMouseButton button;
    float x;
    float y;
    uint8_t clicks;
} PlatformEventMouseButton;

typedef struct PlatformEventMouseWheel {
    float wheel_x;
    float wheel_y;
} PlatformEventMouseWheel;

typedef struct PlatformEventGamepad {
    uint32_t slot;
    PlatformGamepadButton button;
    PlatformGamepadAxis axis;
    float axis_value;
} PlatformEventGamepad;

typedef struct PlatformEvent {
    PlatformEventType type;
    uint64_t timestamp_ticks;
    union {
        PlatformEventWindow window;
        PlatformEventKey key;
        PlatformEventText text;
        PlatformEventMouseMotion mouse_motion;
        PlatformEventMouseButton mouse_button;
        PlatformEventMouseWheel mouse_wheel;
        PlatformEventGamepad gamepad;
    } data;
} PlatformEvent;

bool platform_event_is_window(PlatformEventType type);

bool platform_event_is_key(PlatformEventType type);

bool platform_event_is_mouse(PlatformEventType type);

bool platform_event_is_gamepad(PlatformEventType type);

const char *platform_scancode_name(PlatformScancode scancode);

PlatformScancode platform_scancode_from_name(StringView name);

#endif
