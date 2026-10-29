#ifndef RENDERER_CORE_CAMERA_DEFS_H
#define RENDERER_CORE_CAMERA_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/frustum.h"
#include "math/mat4.h"
#include "math/math_defs.h"
#include "math/quat.h"
#include "math/ray3.h"
#include "math/transform3d.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"

#define CAMERA_DEFAULT_FOV_Y_DEGREES 60.0f
#define CAMERA_DEFAULT_NEAR_CLIP 0.1f
#define CAMERA_DEFAULT_FAR_CLIP 1000.0f
#define CAMERA_DEFAULT_ORTHO_SIZE 10.0f
#define CAMERA_DEFAULT_ASPECT_RATIO (16.0f / 9.0f)
#define CAMERA_NDC_NEAR_Z 0.0f
#define CAMERA_NDC_FAR_Z 1.0f
#define CAMERA_SCREEN_NDC_SCALE 2.0f
#define CAMERA_SCREEN_NDC_OFFSET 1.0f
#define CAMERA_HALF_FACTOR 0.5f
#define CAMERA_FLOAT_ZERO 0.0f
#define CAMERA_FLOAT_ONE 1.0f
#define CAMERA_FLOAT_NEG_ONE (-1.0f)
#define CAMERA_EPSILON 0.000001f
#define CAMERA_DEFAULT_PRIORITY 0
#define CAMERA_DEG_TO_RAD MATH_DEG_TO_RAD_F32
#define CAMERA_DIR_FORWARD_X 0.0f
#define CAMERA_DIR_FORWARD_Y 0.0f
#define CAMERA_DIR_FORWARD_Z (-1.0f)
#define CAMERA_DIR_UP_X 0.0f
#define CAMERA_DIR_UP_Y 1.0f
#define CAMERA_DIR_UP_Z 0.0f

typedef enum CameraProjectionType {
    CAMERA_PROJECTION_ORTHOGRAPHIC = 0,
    CAMERA_PROJECTION_PERSPECTIVE = 1
} CameraProjectionType;

typedef struct CameraComponent {
    CameraProjectionType projection_type;
    float fov_y_degrees;
    float ortho_size;
    float aspect_ratio;
    float near_clip;
    float far_clip;
    bool is_active;
    int32_t priority;
} CameraComponent;

typedef struct CameraFrameUniforms {
    Mat4 view;
    Mat4 projection;
    Mat4 view_projection;
    Mat4 inverse_view_projection;
    Frustum frustum;
    Vec3 eye_pos;
    Vec3 view_dir;
    float viewport_width;
    float viewport_height;
    float near_clip;
    float far_clip;
} CameraFrameUniforms;

#endif
