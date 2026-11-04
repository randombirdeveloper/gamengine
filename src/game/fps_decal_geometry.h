#ifndef GAME_FPS_DECAL_GEOMETRY_H
#define GAME_FPS_DECAL_GEOMETRY_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "game/fps_decal_geometry_defs.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/vec3.h"

ENGINE_NODISCARD bool fps_decal_clip_footprint(
    AABB3 local_bounds, Vec3 local_pos, Vec3 local_norm, float *in_out_size);

ENGINE_NODISCARD Vec3 fps_decal_transform_normal_world_to_local(
    Mat4 world_transform, Vec3 world_norm);

ENGINE_NODISCARD Vec3 fps_decal_transform_normal_local_to_world(
    Mat4 world_transform, Vec3 local_norm);

void fps_decal_build_tangent_frame(
    Vec3 local_norm, Vec3 *out_tangent, Vec3 *out_bitangent);

#endif
