#ifndef GAME_FPS_DECAL_GEOMETRY_H
#define GAME_FPS_DECAL_GEOMETRY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/fps_decal_geometry_defs.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/vec2.h"
#include "math/vec3.h"

typedef struct FpsDecalClippedPolygon {
    Vec3 vertices[FPS_DECAL_MAX_CLIP_VERTS];
    Vec2 uvs[FPS_DECAL_MAX_CLIP_VERTS];
    uint32_t vertex_count;
} FpsDecalClippedPolygon;

ENGINE_NODISCARD bool fps_decal_clip_footprint(
    AABB3 local_bounds, Vec3 local_pos, Vec3 local_norm, float *in_out_size);

void fps_decal_build_unclipped_quad(
    Vec3 center, Vec3 t_half, Vec3 b_half, FpsDecalClippedPolygon *out_poly);

ENGINE_NODISCARD bool fps_decal_clip_polygon_to_bounds(
    AABB3 local_bounds,
    Vec3 local_pos,
    Vec3 local_norm,
    Vec3 local_t_half,
    Vec3 local_b_half,
    FpsDecalClippedPolygon *out_poly);

ENGINE_NODISCARD bool fps_decal_clip_polygon_to_triangle(
    Vec3 tri_v0,
    Vec3 tri_v1,
    Vec3 tri_v2,
    Vec3 local_pos,
    Vec3 local_t_half,
    Vec3 local_b_half,
    FpsDecalClippedPolygon *out_poly);

ENGINE_NODISCARD AABB3 fps_decal_resolve_fridge_subbounds(
    AABB3 body_bounds, Vec3 local_pos, Vec3 local_norm);

void fps_decal_transform_polygon_to_world(
    Mat4 world_transform,
    const Vec3 *local_vertices,
    uint32_t vertex_count,
    Vec3 *out_world_vertices);

void fps_decal_transform_frame_to_world(
    Mat4 world_transform,
    Vec3 local_norm,
    Vec3 local_tangent,
    Vec3 *out_world_norm,
    Vec3 *out_world_tangent,
    Vec3 *out_world_bitangent);

ENGINE_NODISCARD Vec3 fps_decal_transform_normal_world_to_local(
    Mat4 world_transform, Vec3 world_norm);

ENGINE_NODISCARD Vec3 fps_decal_transform_normal_local_to_world(
    Mat4 world_transform, Vec3 local_norm);

void fps_decal_build_tangent_frame(
    Vec3 local_norm, Vec3 *out_tangent, Vec3 *out_bitangent);

#endif
