#include "editor/editor_camera.h"
#include <math.h>
#include <string.h>

EngineResult editor_camera_init(
    EditorCamera *camera,
    EditorMode mode)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(camera, (int)EDITOR_U32_ZERO, sizeof(EditorCamera));
    camera->mode = mode;
    camera->target = vec3_zero();
    camera->yaw = EDITOR_CAMERA_DEFAULT_YAW;
    camera->pitch = EDITOR_CAMERA_DEFAULT_PITCH;
    camera->distance = EDITOR_CAMERA_DEFAULT_ORBIT_DIST;
    camera->fov_deg = EDITOR_CAMERA_DEFAULT_FOV;
    camera->ortho_size = EDITOR_CAMERA_DEFAULT_ORTHO_SIZE;
    camera->near_plane = EDITOR_CAMERA_DEFAULT_NEAR;
    camera->far_plane = EDITOR_CAMERA_DEFAULT_FAR;
    camera->aspect_ratio = (float)UI_DEFAULT_SCREEN_W / (float)UI_DEFAULT_SCREEN_H;
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_set_mode(
    EditorCamera *camera,
    EditorMode mode)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    camera->mode = mode;
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_set_viewport_size(
    EditorCamera *camera,
    float width,
    float height)
{
    if (camera == NULL || width <= EDITOR_F32_ZERO || height <= EDITOR_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    camera->aspect_ratio = width / height;
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_pan(
    EditorCamera *camera,
    float delta_x,
    float delta_y)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (camera->mode == EDITOR_MODE_2D) {
        camera->target.x -= delta_x * camera->ortho_size;
        camera->target.y += delta_y * camera->ortho_size;
    } else {
        float right_x = cosf(camera->yaw);
        float right_z = -sinf(camera->yaw);

        camera->target.x += (right_x * delta_x) * camera->distance;
        camera->target.z += (right_z * delta_x) * camera->distance;
        camera->target.y += delta_y * camera->distance;
    }
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_orbit(
    EditorCamera *camera,
    float delta_yaw,
    float delta_pitch)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (camera->mode == EDITOR_MODE_3D) {
        camera->yaw += delta_yaw;
        camera->pitch += delta_pitch;
        if (camera->pitch > EDITOR_CAMERA_PITCH_LIMIT) {
            camera->pitch = EDITOR_CAMERA_PITCH_LIMIT;
        } else if (camera->pitch < -EDITOR_CAMERA_PITCH_LIMIT) {
            camera->pitch = -EDITOR_CAMERA_PITCH_LIMIT;
        }
    }
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_zoom(
    EditorCamera *camera,
    float delta_zoom)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (camera->mode == EDITOR_MODE_2D) {
        camera->ortho_size -= delta_zoom;
        if (camera->ortho_size < EDITOR_CAMERA_MIN_ORBIT_DIST) {
            camera->ortho_size = EDITOR_CAMERA_MIN_ORBIT_DIST;
        }
    } else {
        camera->distance -= delta_zoom;
        if (camera->distance < EDITOR_CAMERA_MIN_ORBIT_DIST) {
            camera->distance = EDITOR_CAMERA_MIN_ORBIT_DIST;
        } else if (camera->distance > EDITOR_CAMERA_MAX_ORBIT_DIST) {
            camera->distance = EDITOR_CAMERA_MAX_ORBIT_DIST;
        }
    }
    return editor_camera_update_matrices(camera);
}

EngineResult editor_camera_update_matrices(
    EditorCamera *camera)
{
    if (camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (camera->mode == EDITOR_MODE_2D) {
        camera->position = vec3_create(camera->target.x, camera->target.y, camera->distance);
        camera->view_matrix = mat4_look_at_rh(camera->position, camera->target, vec3_up());
        float half_h = camera->ortho_size * EDITOR_F32_HALF;
        float half_w = half_h * camera->aspect_ratio;
        camera->projection_matrix = mat4_ortho_rh_zo(-half_w, half_w, -half_h, half_h, camera->near_plane, camera->far_plane);
    } else {
        float eye_x = camera->target.x + camera->distance * cosf(camera->pitch) * sinf(camera->yaw);
        float eye_y = camera->target.y + camera->distance * sinf(camera->pitch);
        float eye_z = camera->target.z + camera->distance * cosf(camera->pitch) * cosf(camera->yaw);
        camera->position = vec3_create(eye_x, eye_y, eye_z);
        camera->view_matrix = mat4_look_at_rh(camera->position, camera->target, vec3_up());
        float fov_rad = camera->fov_deg * MATH_DEG_TO_RAD_F32;
        camera->projection_matrix = mat4_perspective_rh_zo(fov_rad, camera->aspect_ratio, camera->near_plane, camera->far_plane);
    }
    camera->view_projection_matrix = mat4_mul(camera->projection_matrix, camera->view_matrix);
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_screen_to_ray(
    const EditorCamera *camera,
    float screen_x,
    float screen_y,
    float screen_w,
    float screen_h,
    Ray3 *out_ray)
{
    if (camera == NULL || out_ray == NULL || screen_w <= EDITOR_F32_ZERO || screen_h <= EDITOR_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float ndc_x = (EDITOR_F32_TWO * screen_x / screen_w) - EDITOR_F32_ONE;
    float ndc_y = EDITOR_F32_ONE - (EDITOR_F32_TWO * screen_y / screen_h);

    Mat4 inv_vp;
    if (!mat4_inverse(camera->view_projection_matrix, &inv_vp)) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }

    Vec4 near_clip;
    near_clip.x = ndc_x;
    near_clip.y = ndc_y;
    near_clip.z = EDITOR_F32_ZERO;
    near_clip.w = EDITOR_F32_ONE;

    Vec4 far_clip;
    far_clip.x = ndc_x;
    far_clip.y = ndc_y;
    far_clip.z = EDITOR_F32_ONE;
    far_clip.w = EDITOR_F32_ONE;

    Vec4 near_world = mat4_transform_vec4(inv_vp, near_clip);
    Vec4 far_world = mat4_transform_vec4(inv_vp, far_clip);

    if (fabsf(near_world.w) < MATH_EPSILON_F32 || fabsf(far_world.w) < MATH_EPSILON_F32) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }

    Vec3 p_near = vec3_scale(vec3_create(near_world.x, near_world.y, near_world.z), EDITOR_F32_ONE / near_world.w);
    Vec3 p_far = vec3_scale(vec3_create(far_world.x, far_world.y, far_world.z), EDITOR_F32_ONE / far_world.w);

    Vec3 dir = vec3_sub(p_far, p_near);
    float len = vec3_length(dir);
    if (len < MATH_EPSILON_F32) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    dir = vec3_scale(dir, EDITOR_F32_ONE / len);

    *out_ray = ray3_create(p_near, dir);
    return ENGINE_RESULT_OK;
}
