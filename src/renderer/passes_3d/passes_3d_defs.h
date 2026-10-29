#ifndef RENDERER_PASSES_3D_PASSES_3D_DEFS_H
#define RENDERER_PASSES_3D_PASSES_3D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_types.h"
#include "scene/scene_defs.h"

#define LIGHT_3D_TYPE_DIRECTIONAL (1U)
#define LIGHT_3D_TYPE_POINT (2U)
#define LIGHT_3D_TYPE_SPOT (3U)

#define MESH_3D_MAX_MATERIAL_OVERRIDES (16U)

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

#endif
