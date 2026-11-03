#ifndef RENDERER_SKINNED_MESH_PASS_DEFS_H
#define RENDERER_SKINNED_MESH_PASS_DEFS_H

#include <stdint.h>
#include "math/mat4.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_defs.h"

#define SKINNED_MESH_MAX_JOINTS 32U
#define SKINNED_MESH_PASS_VERTEX_ATTRIBUTES 5U
#define SKINNED_MESH_PASS_COUNT_ZERO 0U
#define SKINNED_MESH_PASS_COUNT_ONE 1U
#define SKINNED_MESH_PASS_SLOT_ZERO 0U

typedef struct FpsGpuSkinnedUniforms {
    Mat4 view_projection;
    Mat4 model;
    Vec4 tint;
    Mat4 bone_palette[SKINNED_MESH_MAX_JOINTS];
} FpsGpuSkinnedUniforms;

#endif
