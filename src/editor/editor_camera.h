#ifndef EDITOR_EDITOR_CAMERA_H
#define EDITOR_EDITOR_CAMERA_H

#include "editor/editor_defs.h"
#include "math/mat4.h"
#include "math/ray3.h"
#include "math/vec3.h"

typedef struct EditorCamera {
    EditorMode mode;
    Vec3 position;
    Vec3 target;
    float yaw;
    float pitch;
    float distance;
    float fov_deg;
    float ortho_size;
    float near_plane;
    float far_plane;
    float aspect_ratio;
    Mat4 view_matrix;
    Mat4 projection_matrix;
    Mat4 view_projection_matrix;
} EditorCamera;

ENGINE_NODISCARD EngineResult editor_camera_init(
    EditorCamera *camera,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_camera_set_mode(
    EditorCamera *camera,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_camera_set_viewport_size(
    EditorCamera *camera,
    float width,
    float height);

ENGINE_NODISCARD EngineResult editor_camera_pan(
    EditorCamera *camera,
    float delta_x,
    float delta_y);

ENGINE_NODISCARD EngineResult editor_camera_orbit(
    EditorCamera *camera,
    float delta_yaw,
    float delta_pitch);

ENGINE_NODISCARD EngineResult editor_camera_zoom(
    EditorCamera *camera,
    float delta_zoom);

ENGINE_NODISCARD EngineResult editor_camera_update_matrices(
    EditorCamera *camera);

ENGINE_NODISCARD EngineResult editor_camera_screen_to_ray(
    const EditorCamera *camera,
    float screen_x,
    float screen_y,
    float screen_w,
    float screen_h,
    Ray3 *out_ray);

#endif
