#include "editor/editor_camera_controller.h"
#include <string.h>

EngineResult editor_camera_controller_init(
    EditorCameraController *ctrl,
    EditorCamera *camera)
{
    if (ctrl == NULL || camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctrl, (int)CAM_CTRL_F32_ZERO, sizeof(EditorCameraController));
    ctrl->camera = camera;
    ctrl->nav_state = CAM_NAV_STATE_IDLE;
    ctrl->is_navigating = false;
    ctrl->orbit_sens = CAM_CTRL_ORBIT_SENSITIVITY;
    ctrl->pan_sens = CAM_CTRL_PAN_SENSITIVITY;
    ctrl->zoom_sens = CAM_CTRL_ZOOM_SENSITIVITY;
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_controller_mouse_down(
    EditorCameraController *ctrl,
    uint32_t button,
    float mouse_x,
    float mouse_y,
    bool is_alt_down)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->last_mouse_x = mouse_x;
    ctrl->last_mouse_y = mouse_y;

    if (button == CAM_CTRL_MOUSE_RIGHT) {
        ctrl->nav_state = (ctrl->camera->mode == EDITOR_MODE_3D) ? CAM_NAV_STATE_ORBIT : CAM_NAV_STATE_PAN;
        ctrl->is_navigating = true;
        return ENGINE_RESULT_OK;
    }
    if (button == CAM_CTRL_MOUSE_MIDDLE || (button == CAM_CTRL_MOUSE_LEFT && is_alt_down)) {
        ctrl->nav_state = CAM_NAV_STATE_PAN;
        ctrl->is_navigating = true;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_controller_mouse_up(
    EditorCameraController *ctrl,
    uint32_t button)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (button == CAM_CTRL_MOUSE_RIGHT || button == CAM_CTRL_MOUSE_MIDDLE || button == CAM_CTRL_MOUSE_LEFT) {
        ctrl->nav_state = CAM_NAV_STATE_IDLE;
        ctrl->is_navigating = false;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_controller_mouse_move(
    EditorCameraController *ctrl,
    float mouse_x,
    float mouse_y)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ctrl->is_navigating || ctrl->nav_state == CAM_NAV_STATE_IDLE) {
        ctrl->last_mouse_x = mouse_x;
        ctrl->last_mouse_y = mouse_y;
        return ENGINE_RESULT_OK;
    }
    float dx = mouse_x - ctrl->last_mouse_x;
    float dy = mouse_y - ctrl->last_mouse_y;
    ctrl->last_mouse_x = mouse_x;
    ctrl->last_mouse_y = mouse_y;

    if (ctrl->nav_state == CAM_NAV_STATE_ORBIT) {
        float dyaw = dx * ctrl->orbit_sens;
        float dpitch = -dy * ctrl->orbit_sens;
        return editor_camera_orbit(ctrl->camera, dyaw, dpitch);
    }
    if (ctrl->nav_state == CAM_NAV_STATE_PAN) {
        float px = -dx * ctrl->pan_sens;
        float py = dy * ctrl->pan_sens;
        return editor_camera_pan(ctrl->camera, px, py);
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_controller_scroll(
    EditorCameraController *ctrl,
    float wheel_delta)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float zoom_amount = wheel_delta * ctrl->zoom_sens;
    return editor_camera_zoom(ctrl->camera, zoom_amount);
}

EngineResult editor_camera_controller_focus(
    EditorCameraController *ctrl,
    Vec3 target_position)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->camera->target = target_position;
    return editor_camera_update_matrices(ctrl->camera);
}

EngineResult editor_camera_controller_reset(
    EditorCameraController *ctrl)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->camera->yaw = CAM_CTRL_DEFAULT_YAW;
    ctrl->camera->pitch = CAM_CTRL_DEFAULT_PITCH;
    ctrl->camera->distance = CAM_CTRL_DEFAULT_DIST;
    ctrl->camera->ortho_size = CAM_CTRL_DEFAULT_ORTHO_SZ;
    ctrl->camera->target.x = CAM_CTRL_F32_ZERO;
    ctrl->camera->target.y = CAM_CTRL_F32_ZERO;
    ctrl->camera->target.z = CAM_CTRL_F32_ZERO;
    ctrl->nav_state = CAM_NAV_STATE_IDLE;
    ctrl->is_navigating = false;
    return editor_camera_update_matrices(ctrl->camera);
}

EngineResult editor_camera_controller_toggle_mode(
    EditorCameraController *ctrl)
{
    if (ctrl == NULL || ctrl->camera == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EditorMode next_mode = (ctrl->camera->mode == EDITOR_MODE_2D) ? EDITOR_MODE_3D : EDITOR_MODE_2D;
    return editor_camera_set_mode(ctrl->camera, next_mode);
}

bool editor_camera_controller_is_navigating(
    const EditorCameraController *ctrl)
{
    return (ctrl != NULL) && ctrl->is_navigating;
}
