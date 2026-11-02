#include "game/fps_view_mesh.h"
#include <math.h>
#include <string.h>
#include "assets/mesh_obj_loader.h"
#include "core/core_defs.h"
#include "math/scalar_ops.h"
#include "renderer/sw3d/sw3d_raster.h"

void fps_view_mesh_normalize(AssetMesh3D *mesh)
{
    if (mesh == NULL || mesh->vertices == NULL || mesh->vertex_count == FPS_VIEW_MESH_U32_ZERO) {
        return;
    }
    float min_x = mesh->vertices[INDEX_FIRST].position.x;
    float max_x = min_x;
    float min_y = mesh->vertices[INDEX_FIRST].position.y;
    float max_y = min_y;
    float min_z = mesh->vertices[INDEX_FIRST].position.z;
    float max_z = min_z;

    for (uint32_t i = FPS_VIEW_MESH_U32_ONE; i < mesh->vertex_count; i += FPS_VIEW_MESH_U32_ONE) {
        float x = mesh->vertices[i].position.x;
        float y = mesh->vertices[i].position.y;
        float z = mesh->vertices[i].position.z;
        if (x < min_x) { min_x = x; }
        if (x > max_x) { max_x = x; }
        if (y < min_y) { min_y = y; }
        if (y > max_y) { max_y = y; }
        if (z < min_z) { min_z = z; }
        if (z > max_z) { max_z = z; }
    }

    float cx = (min_x + max_x) * FPS_VIEW_MESH_HALF;
    float cz = (min_z + max_z) * FPS_VIEW_MESH_HALF;
    float extent_x = max_x - min_x;
    float extent_y = max_y - min_y;
    float extent_z = max_z - min_z;
    float max_extent = extent_x;
    if (extent_y > max_extent) { max_extent = extent_y; }
    if (extent_z > max_extent) { max_extent = extent_z; }
    float inv = (max_extent > FPS_VIEW_MESH_EPSILON) ? (FPS_VIEW_MESH_F32_ONE / max_extent) : FPS_VIEW_MESH_F32_ONE;

    for (uint32_t i = FPS_VIEW_MESH_U32_ZERO; i < mesh->vertex_count; i += FPS_VIEW_MESH_U32_ONE) {
        mesh->vertices[i].position.x = (mesh->vertices[i].position.x - cx) * inv;
        mesh->vertices[i].position.y = (mesh->vertices[i].position.y - min_y) * inv;
        mesh->vertices[i].position.z = (mesh->vertices[i].position.z - cz) * inv;
    }
    mesh->total_bounds = aabb3_create(
        vec3_create((min_x - cx) * inv, FPS_VIEW_MESH_F32_ZERO, (min_z - cz) * inv),
        vec3_create((max_x - cx) * inv, extent_y * inv, (max_z - cz) * inv));
    for (uint32_t index = FPS_VIEW_MESH_U32_ZERO; index < mesh->submesh_count; index += FPS_VIEW_MESH_U32_ONE) {
        mesh->submeshes[index].local_bounds = mesh->total_bounds;
    }
}

EngineResult fps_view_mesh_load_vfs_raw(
    Allocator *allocator,
    VfsContext *vfs,
    const char *vfs_path,
    AssetMesh3D **out_mesh)
{
    if (allocator == NULL || vfs == NULL || vfs_path == NULL || out_mesh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mesh = NULL;
    uint8_t *file_bytes = NULL;
    size_t file_size = SIZE_ZERO;
    EngineResult res = vfs_context_read_entire_file(vfs, string_view_from_cstr(vfs_path), allocator, &file_bytes, &file_size);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    AssetMesh3D *mesh = NULL;
    res = mesh_obj_load_from_bytes(allocator, file_bytes, file_size, &mesh);
    engine_result_ignore(allocator_free(allocator, file_bytes, file_size));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    *out_mesh = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult fps_view_mesh_load_vfs(Allocator *allocator, VfsContext *vfs, const char *path, AssetMesh3D **out_mesh)
{
    EngineResult status = fps_view_mesh_load_vfs_raw(allocator, vfs, path, out_mesh);
    if (status == ENGINE_RESULT_OK) { fps_view_mesh_normalize(*out_mesh); }
    return status;
}

void fps_view_mesh_free(
    Allocator *allocator,
    AssetMesh3D *mesh)
{
    if (allocator == NULL || mesh == NULL) {
        return;
    }
    engine_result_ignore(mesh_obj_free(allocator, mesh));
}

static Vec3 transform_vertex(
    Vec3 v,
    Vec3 scale,
    float cos_yaw,
    float sin_yaw,
    float cos_pitch,
    float sin_pitch,
    Vec3 pos)
{
    float sx = v.x * scale.x;
    float sy = v.y * scale.y;
    float sz = v.z * scale.z;

    float py = sy * cos_pitch - sz * sin_pitch;
    float pz = sy * sin_pitch + sz * cos_pitch;

    float wx = sx * cos_yaw + pz * sin_yaw;
    float wz = -sx * sin_yaw + pz * cos_yaw;

    return vec3_create(wx + pos.x, py + pos.y, wz + pos.z);
}

void fps_view_mesh_draw(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    const AssetMesh3D *mesh,
    Vec3 position,
    float yaw_degrees,
    float pitch_degrees,
    Vec3 scale,
    uint32_t color,
    Vec3 light_dir)
{
    if (target == NULL || cam == NULL || mesh == NULL || mesh->vertices == NULL || mesh->indices == NULL) {
        return;
    }
    float ry = yaw_degrees * FPS_VIEW_MESH_DEG_TO_RAD;
    float rp = pitch_degrees * FPS_VIEW_MESH_DEG_TO_RAD;
    float cos_y = cosf(ry), sin_y = sinf(ry);
    float cos_p = cosf(rp), sin_p = sinf(rp);

    for (uint32_t i = FPS_VIEW_MESH_U32_ZERO; i + FPS_VIEW_MESH_INDEX_2 < mesh->index_count; i += FPS_VIEW_MESH_INDEX_STEP) {
        uint32_t i0 = mesh->indices[i];
        uint32_t i1 = mesh->indices[i + FPS_VIEW_MESH_INDEX_1];
        uint32_t i2 = mesh->indices[i + FPS_VIEW_MESH_INDEX_2];
        if (i0 >= mesh->vertex_count || i1 >= mesh->vertex_count || i2 >= mesh->vertex_count) {
            continue;
        }
        Vec3 p0 = transform_vertex(mesh->vertices[i0].position, scale, cos_y, sin_y, cos_p, sin_p, position);
        Vec3 p1 = transform_vertex(mesh->vertices[i1].position, scale, cos_y, sin_y, cos_p, sin_p, position);
        Vec3 p2 = transform_vertex(mesh->vertices[i2].position, scale, cos_y, sin_y, cos_p, sin_p, position);

        Vec3 e1 = vec3_sub(p1, p0);
        Vec3 e2 = vec3_sub(p2, p0);
        Vec3 norm = vec3_cross(e1, e2);
        float len_sq = vec3_dot(norm, norm);
        if (len_sq < FPS_VIEW_MESH_EPSILON) {
            continue;
        }
        norm = vec3_scale(norm, FPS_VIEW_MESH_F32_ONE / sqrtf(len_sq));

        Vec3 cam_dir = vec3_sub(cam->position, p0);
        if (vec3_dot(norm, cam_dir) < FPS_VIEW_MESH_F32_ZERO) {
            norm = vec3_scale(norm, -FPS_VIEW_MESH_F32_ONE);
            Vec3 tri_rev[FPS_VIEW_MESH_VERT_PER_TRI] = { p0, p2, p1 };
            sw3d_raster_draw_polygon_3d(target, cam, tri_rev, FPS_VIEW_MESH_VERT_PER_TRI, color, norm, light_dir);
        } else {
            Vec3 tri[FPS_VIEW_MESH_VERT_PER_TRI] = { p0, p1, p2 };
            sw3d_raster_draw_polygon_3d(target, cam, tri, FPS_VIEW_MESH_VERT_PER_TRI, color, norm, light_dir);
        }
    }
}
