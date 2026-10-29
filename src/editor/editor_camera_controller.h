#ifndef EDITOR_EDITOR_CAMERA_CONTROLLER_H
#define EDITOR_EDITOR_CAMERA_CONTROLLER_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_camera.h"
#include "editor/editor_camera_controller_defs.h"
#include "math/vec3.h"

typedef struct EditorCameraController {
    EditorCamera *camera;
    EditorCameraNavState nav_state;
    float last_mouse_x;
    float last_mouse_y;
    bool is_navigating;
    float orbit_sens;
    float pan_sens;
    float zoom_sens;
} EditorCameraController;

ENGINE_NODISCARD EngineResult editor_camera_controller_init(
    EditorCameraController *ctrl,
    EditorCamera *camera);

ENGINE_NODISCARD EngineResult editor_camera_controller_mouse_down(
    EditorCameraController *ctrl,
    uint32_t button,
    float mouse_x,
    float mouse_y,
    bool is_alt_down);

ENGINE_NODISCARD EngineResult editor_camera_controller_mouse_up(
    EditorCameraController *ctrl,
    uint32_t button);

ENGINE_NODISCARD EngineResult editor_camera_controller_mouse_move(
    EditorCameraController *ctrl,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult editor_camera_controller_scroll(
    EditorCameraController *ctrl,
    float wheel_delta);

ENGINE_NODISCARD EngineResult editor_camera_controller_focus(
    EditorCameraController *ctrl,
    Vec3 target_position);

ENGINE_NODISCARD EngineResult editor_camera_controller_reset(
    EditorCameraController *ctrl);

ENGINE_NODISCARD EngineResult editor_camera_controller_toggle_mode(
    EditorCameraController *ctrl);

ENGINE_NODISCARD bool editor_camera_controller_is_navigating(
    const EditorCameraController *ctrl);

#endif
