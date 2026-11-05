#ifndef GAME_FPS_VIEW_MESH_H
#define GAME_FPS_VIEW_MESH_H

#include "assets/mesh_3d_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_view_mesh_defs.h"
#include "math/vec3.h"
#include "memory/allocator.h"
#include "renderer/sw3d/sw3d_clip.h"
#include "renderer/sw3d/sw3d_target.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult fps_view_mesh_load_vfs(
    Allocator *allocator,
    VfsContext *vfs,
    const char *vfs_path,
    AssetMesh3D **out_mesh);

ENGINE_NODISCARD EngineResult fps_view_mesh_load_vfs_raw(
    Allocator *allocator, VfsContext *vfs, const char *vfs_path, AssetMesh3D **out_mesh);

void fps_view_mesh_free(
    Allocator *allocator,
    AssetMesh3D *mesh);

void fps_view_mesh_normalize(AssetMesh3D *mesh);

void fps_view_mesh_draw(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    const AssetMesh3D *mesh,
    Vec3 position,
    float yaw_degrees,
    float pitch_degrees,
    Vec3 scale,
    uint32_t color,
    Vec3 light_dir);

#endif
