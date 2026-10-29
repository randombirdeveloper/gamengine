#ifndef EDITOR_EDITOR_CAMERA_PREVIEW_H
#define EDITOR_EDITOR_CAMERA_PREVIEW_H

#include <stdbool.h>
#include <stdint.h>
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_camera_preview_defs.h"
#include "ui/ui_defs.h"

typedef struct EditorCameraPreview {
    Handle camera_entity;
    float fov;
    float aspect;
    float near_clip;
    float far_clip;
    bool is_active;
} EditorCameraPreview;

ENGINE_NODISCARD EngineResult editor_camera_preview_init(
    EditorCameraPreview *preview);

ENGINE_NODISCARD EngineResult editor_camera_preview_set_active_camera(
    EditorCameraPreview *preview,
    Handle camera_entity,
    float fov,
    float aspect,
    float near_clip,
    float far_clip);

ENGINE_NODISCARD EngineResult editor_camera_preview_clear(
    EditorCameraPreview *preview);

ENGINE_NODISCARD bool editor_camera_preview_is_active(
    const EditorCameraPreview *preview);

ENGINE_NODISCARD EngineResult editor_camera_preview_compute_bounds(
    const EditorCameraPreview *preview,
    float vp_x,
    float vp_y,
    float vp_w,
    float vp_h,
    UiRect *out_rect);

ENGINE_NODISCARD EngineResult editor_camera_preview_render(
    const EditorCameraPreview *preview,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *bounds);

#endif
