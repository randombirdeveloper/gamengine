#ifndef HOST_HOST_VIEWPORT_H
#define HOST_HOST_VIEWPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"

typedef enum HostViewKind {
    HOST_VIEW_SCENE = 0,
    HOST_VIEW_GAME = 1,
    HOST_VIEW_PIP = 2
} HostViewKind;

typedef struct HostFrame {
    const uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
} HostFrame;

typedef struct HostViewport HostViewport;

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_create(
    EngineHost *host,
    HostViewKind kind,
    uint32_t width,
    uint32_t height,
    HostViewport **out_viewport);

ENGINE_API EngineResult host_viewport_destroy(
    HostViewport *viewport);

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_resize(
    HostViewport *viewport,
    uint32_t new_width,
    uint32_t new_height);

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_render(
    HostViewport *viewport,
    HostFrame *out_frame);

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_pan(
    HostViewport *viewport,
    float delta_x,
    float delta_y);

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_zoom(
    HostViewport *viewport,
    float zoom_factor);

ENGINE_API ENGINE_NODISCARD EngineResult host_viewport_set_camera(
    HostViewport *viewport,
    float cam_x,
    float cam_y,
    float zoom);

ENGINE_API void host_viewport_update_camera_follow(
    HostViewport *viewport,
    float delta_time_seconds);

ENGINE_API uint32_t host_viewport_get_width(
    const HostViewport *viewport);

ENGINE_API uint32_t host_viewport_get_height(
    const HostViewport *viewport);

#endif
