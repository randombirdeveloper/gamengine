#ifndef RENDERER_CORE_CAMERA_SYSTEM_H
#define RENDERER_CORE_CAMERA_SYSTEM_H

#include "renderer/core/camera_defs.h"

ENGINE_NODISCARD EngineResult camera_component_default_ortho(CameraComponent *out_camera, float ortho_size, float aspect_ratio);

ENGINE_NODISCARD EngineResult camera_component_default_perspective(CameraComponent *out_camera, float fov_y_degrees, float aspect_ratio);

ENGINE_NODISCARD EngineResult camera_system_build_frame_uniforms(
    const Transform3D *transform,
    const CameraComponent *camera,
    float viewport_width,
    float viewport_height,
    CameraFrameUniforms *out_uniforms
);

ENGINE_NODISCARD EngineResult camera_unproject_screen_to_ray3(
    const CameraFrameUniforms *uniforms,
    Vec2 screen_pos,
    Ray3 *out_ray
);

#endif
