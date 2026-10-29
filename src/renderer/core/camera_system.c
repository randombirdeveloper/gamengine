#include "renderer/core/camera_system.h"
#include <stddef.h>
#include "math/scalar_ops.h"

EngineResult camera_component_default_ortho(CameraComponent *out_camera, float ortho_size, float aspect_ratio)
{
    if (out_camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ortho_size <= CAMERA_EPSILON) {
        ortho_size = CAMERA_DEFAULT_ORTHO_SIZE;
    }
    if (aspect_ratio <= CAMERA_EPSILON) {
        aspect_ratio = CAMERA_DEFAULT_ASPECT_RATIO;
    }
    out_camera->projection_type = CAMERA_PROJECTION_ORTHOGRAPHIC;
    out_camera->fov_y_degrees = CAMERA_DEFAULT_FOV_Y_DEGREES;
    out_camera->ortho_size = ortho_size;
    out_camera->aspect_ratio = aspect_ratio;
    out_camera->near_clip = CAMERA_DEFAULT_NEAR_CLIP;
    out_camera->far_clip = CAMERA_DEFAULT_FAR_CLIP;
    out_camera->is_active = true;
    out_camera->priority = CAMERA_DEFAULT_PRIORITY;
    return ENGINE_RESULT_OK;
}

EngineResult camera_component_default_perspective(CameraComponent *out_camera, float fov_y_degrees, float aspect_ratio)
{
    if (out_camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (fov_y_degrees <= CAMERA_EPSILON) {
        fov_y_degrees = CAMERA_DEFAULT_FOV_Y_DEGREES;
    }
    if (aspect_ratio <= CAMERA_EPSILON) {
        aspect_ratio = CAMERA_DEFAULT_ASPECT_RATIO;
    }
    out_camera->projection_type = CAMERA_PROJECTION_PERSPECTIVE;
    out_camera->fov_y_degrees = fov_y_degrees;
    out_camera->ortho_size = CAMERA_DEFAULT_ORTHO_SIZE;
    out_camera->aspect_ratio = aspect_ratio;
    out_camera->near_clip = CAMERA_DEFAULT_NEAR_CLIP;
    out_camera->far_clip = CAMERA_DEFAULT_FAR_CLIP;
    out_camera->is_active = true;
    out_camera->priority = CAMERA_DEFAULT_PRIORITY;
    return ENGINE_RESULT_OK;
}

EngineResult camera_system_build_frame_uniforms(
    const Transform3D *transform,
    const CameraComponent *camera,
    float viewport_width,
    float viewport_height,
    CameraFrameUniforms *out_uniforms
)
{
    if (transform == NULL || camera == NULL || out_uniforms == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (viewport_width <= CAMERA_EPSILON || viewport_height <= CAMERA_EPSILON) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (camera->near_clip <= CAMERA_EPSILON || camera->far_clip <= camera->near_clip) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float aspect = camera->aspect_ratio;
    if (aspect <= CAMERA_EPSILON) {
        aspect = viewport_width / viewport_height;
    }

    if (camera->projection_type == CAMERA_PROJECTION_ORTHOGRAPHIC) {
        float half_h = camera->ortho_size * CAMERA_HALF_FACTOR;
        float half_w = half_h * aspect;
        out_uniforms->projection = mat4_ortho_rh_zo(
            -half_w,
            half_w,
            -half_h,
            half_h,
            camera->near_clip,
            camera->far_clip
        );
    } else {
        float fov_rad = camera->fov_y_degrees * CAMERA_DEG_TO_RAD;
        out_uniforms->projection = mat4_perspective_rh_zo(
            fov_rad,
            aspect,
            camera->near_clip,
            camera->far_clip
        );
    }

    Vec3 forward = vec3_create(CAMERA_DIR_FORWARD_X, CAMERA_DIR_FORWARD_Y, CAMERA_DIR_FORWARD_Z);
    Vec3 up = vec3_create(CAMERA_DIR_UP_X, CAMERA_DIR_UP_Y, CAMERA_DIR_UP_Z);

    Vec3 view_dir = quat_rotate_vec3(transform->rotation, forward);
    Vec3 cam_up = quat_rotate_vec3(transform->rotation, up);
    Vec3 target = vec3_add(transform->position, view_dir);

    out_uniforms->view = mat4_look_at_rh(transform->position, target, cam_up);
    out_uniforms->view_projection = mat4_mul(out_uniforms->projection, out_uniforms->view);

    if (!mat4_inverse(out_uniforms->view_projection, &out_uniforms->inverse_view_projection)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    out_uniforms->frustum = frustum_from_view_proj(out_uniforms->view_projection);
    out_uniforms->eye_pos = transform->position;
    out_uniforms->view_dir = view_dir;
    out_uniforms->viewport_width = viewport_width;
    out_uniforms->viewport_height = viewport_height;
    out_uniforms->near_clip = camera->near_clip;
    out_uniforms->far_clip = camera->far_clip;

    return ENGINE_RESULT_OK;
}

EngineResult camera_unproject_screen_to_ray3(
    const CameraFrameUniforms *uniforms,
    Vec2 screen_pos,
    Ray3 *out_ray
)
{
    if (uniforms == NULL || out_ray == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (uniforms->viewport_width <= CAMERA_EPSILON || uniforms->viewport_height <= CAMERA_EPSILON) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float ndc_x = (CAMERA_SCREEN_NDC_SCALE * (screen_pos.x / uniforms->viewport_width)) - CAMERA_SCREEN_NDC_OFFSET;
    float ndc_y = CAMERA_SCREEN_NDC_OFFSET - (CAMERA_SCREEN_NDC_SCALE * (screen_pos.y / uniforms->viewport_height));

    Vec4 near_clip_pt = vec4_create(ndc_x, ndc_y, CAMERA_NDC_NEAR_Z, CAMERA_FLOAT_ONE);
    Vec4 far_clip_pt = vec4_create(ndc_x, ndc_y, CAMERA_NDC_FAR_Z, CAMERA_FLOAT_ONE);

    Vec4 near_world_h = mat4_transform_vec4(uniforms->inverse_view_projection, near_clip_pt);
    Vec4 far_world_h = mat4_transform_vec4(uniforms->inverse_view_projection, far_clip_pt);

    if (math_abs_f32(near_world_h.w) <= CAMERA_EPSILON || math_abs_f32(far_world_h.w) <= CAMERA_EPSILON) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    float inv_near_w = CAMERA_FLOAT_ONE / near_world_h.w;
    float inv_far_w = CAMERA_FLOAT_ONE / far_world_h.w;

    Vec3 near_world = vec3_create(
        near_world_h.x * inv_near_w,
        near_world_h.y * inv_near_w,
        near_world_h.z * inv_near_w
    );
    Vec3 far_world = vec3_create(
        far_world_h.x * inv_far_w,
        far_world_h.y * inv_far_w,
        far_world_h.z * inv_far_w
    );

    Vec3 ray_dir = vec3_sub(far_world, near_world);
    float dir_len = vec3_length(ray_dir);
    if (dir_len <= CAMERA_EPSILON) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    ray_dir = vec3_scale(ray_dir, CAMERA_FLOAT_ONE / dir_len);
    *out_ray = ray3_create(near_world, ray_dir);

    return ENGINE_RESULT_OK;
}
