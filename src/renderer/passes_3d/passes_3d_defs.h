#ifndef RENDERER_PASSES_3D_PASSES_3D_DEFS_H
#define RENDERER_PASSES_3D_PASSES_3D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/frustum.h"
#include "math/mat4.h"
#include "math/ray3.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_types.h"
#include "scene/scene_defs.h"

#define LIGHT_3D_TYPE_DIRECTIONAL (1U)
#define LIGHT_3D_TYPE_POINT (2U)
#define LIGHT_3D_TYPE_SPOT (3U)

#define MESH_3D_MAX_MATERIAL_OVERRIDES (16U)
#define PASSES_3D_MAX_VISIBLE_MESHES (1024U)
#define PASSES_3D_MAX_LIGHTS (16U)

#define PASSES_3D_INDEX_ZERO (0U)
#define PASSES_3D_U32_ZERO (0U)
#define PASSES_3D_U32_ONE (1U)
#define PASSES_3D_U32_TWO (2U)
#define PASSES_3D_U32_THREE (3U)

#define PASSES_3D_FLOAT_ZERO (0.0f)
#define PASSES_3D_FLOAT_HALF (0.5f)
#define PASSES_3D_FLOAT_ONE (1.0f)

#define PASSES_3D_DEFAULT_LIGHT_INTENSITY (1.0f)
#define PASSES_3D_DEFAULT_LIGHT_RANGE (10.0f)
#define PASSES_3D_DEFAULT_SPOT_INNER (0.349066f)
#define PASSES_3D_DEFAULT_SPOT_OUTER (0.523599f)
#define PASSES_3D_DEFAULT_SHADOW_BIAS (0.005f)
#define PASSES_3D_DEFAULT_SHADOW_RES (1024U)

#define PASSES_3D_DEFAULT_EXPOSURE (1.0f)

#define COMPONENT_NAME_STATIC_MESH_3D "StaticMesh3DComponent"
#define COMPONENT_NAME_LIGHT_3D "Light3DComponent"
#define COMPONENT_NAME_SKYBOX "SkyboxComponent"

#define FIELD_NAME_MESH_ASSET_ID "mesh_asset_id"
#define FIELD_NAME_CAST_SHADOWS "cast_shadows"
#define FIELD_NAME_RECEIVE_SHADOWS "receive_shadows"
#define FIELD_NAME_VISIBLE "visible"

#define FIELD_NAME_CUBEMAP_ASSET_ID "cubemap_asset_id"
#define FIELD_NAME_TINT_COLOR "tint_color"
#define FIELD_NAME_EXPOSURE "exposure"
#define FIELD_NAME_ENABLED "enabled"

#define FIELD_NAME_LIGHT_TYPE "type"
#define FIELD_NAME_LIGHT_COLOR "color"
#define FIELD_NAME_LIGHT_INTENSITY "intensity"
#define FIELD_NAME_LIGHT_RANGE "range"
#define FIELD_NAME_LIGHT_INNER_CONE "inner_cone_angle"
#define FIELD_NAME_LIGHT_OUTER_CONE "outer_cone_angle"
#define FIELD_NAME_LIGHT_SHADOW_BIAS "shadow_bias"
#define FIELD_NAME_LIGHT_SHADOW_RES "shadow_map_resolution"

#define PASSES_3D_SCHEMA_VERSION_ONE (1U)

#define SHADOW_DEPTH_PASS_NAME "ShadowDepthPass"
#define FORWARD_LIT_PASS_NAME "ForwardLitPass"
#define SKYBOX_PASS_NAME "SkyboxPass"
#define DEBUG_3D_PASS_NAME "Debug3DPass"

#define SHADOW_DEPTH_LAYER (0U)
#define FORWARD_LIT_LAYER (1U)
#define SKYBOX_LAYER (2U)
#define DEBUG_3D_LAYER (3U)

#define DEBUG_3D_MAX_LINES (4096U)
#define DEBUG_3D_VERTICES_PER_LINE (2U)
#define DEBUG_3D_BOX_LINE_COUNT (12U)
#define DEBUG_3D_BOX_VERTICES (24U)
#define DEBUG_3D_AXES_LINE_COUNT (3U)
#define DEBUG_3D_AXES_VERTICES (6U)
#define DEBUG_3D_ALIGN_VERTEX (16U)

#define SKYBOX_CUBE_VERTICES (36U)

#define PASSES_3D_UP_VECTOR_Y (1.0f)
#define PASSES_3D_SHADOW_DISTANCE (50.0f)
#define PASSES_3D_SHADOW_NEAR (0.1f)
#define PASSES_3D_SHADOW_FAR (100.0f)
#define PASSES_3D_SHADOW_EXTENT (20.0f)
#define PASSES_3D_CLEAR_DEPTH_ONE (1.0f)
#define PASSES_3D_CLEAR_STENCIL_ZERO (0U)

#define CAMERA_3D_DEFAULT_MOVE_SPEED (10.0f)
#define CAMERA_3D_DEFAULT_SENSITIVITY (0.1f)
#define CAMERA_3D_MIN_PITCH (-89.0f)
#define CAMERA_3D_MAX_PITCH (89.0f)
#define CAMERA_3D_DEFAULT_FOV (60.0f)
#define CAMERA_3D_MIN_FOV (10.0f)
#define CAMERA_3D_MAX_FOV (120.0f)
#define CAMERA_3D_DEFAULT_NEAR (0.1f)
#define CAMERA_3D_DEFAULT_FAR (1000.0f)
#define CAMERA_3D_DEFAULT_DAMPING (15.0f)
#define CAMERA_3D_TRAUMA_DECAY (1.5f)
#define CAMERA_3D_MAX_TRAUMA (1.0f)
#define CAMERA_3D_SHAKE_MAX_OFFSET (0.2f)
#define CAMERA_3D_SHAKE_MAX_ANGLE (2.0f)
#define CAMERA_3D_YAW_WRAP (360.0f)
#define CAMERA_3D_DEG_TO_RAD (0.0174532925f)
#define CAMERA_3D_SHAKE_FREQ_X (15.0)
#define CAMERA_3D_SHAKE_FREQ_Y (17.0)
#define CAMERA_3D_SHAKE_FREQ_ROT (19.0)

typedef struct DebugVertex3D {
    Vec3 position;
    Vec4 color;
} DebugVertex3D;

typedef struct GpuObjectUniforms3D {
    Mat4 view_projection;
    Mat4 model;
    Vec4 tint;
} GpuObjectUniforms3D;

#endif
