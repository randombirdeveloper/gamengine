#include "renderer/sw3d/sw3d_raster.h"
#include <math.h>
#include "core/core_defs.h"
#include "renderer/sw3d/sw3d_defs.h"

static uint32_t apply_lighting_and_fog(uint32_t base_color, float light_factor, float depth)
{
    float lf = (light_factor < SW3D_LIGHT_MIN) ? SW3D_LIGHT_MIN : ((light_factor > SW3D_LIGHT_MAX) ? SW3D_LIGHT_MAX : light_factor);
    uint32_t r = (uint32_t)(((float)((base_color >> SW3D_BYTE_SHIFT_RED) & SW3D_BYTE_MASK) * lf));
    uint32_t g = (uint32_t)(((float)((base_color >> SW3D_BYTE_SHIFT_GREEN) & SW3D_BYTE_MASK) * lf));
    uint32_t b = (uint32_t)(((float)(base_color & SW3D_BYTE_MASK) * lf));
    r = (r > SW3D_BYTE_MASK) ? SW3D_BYTE_MASK : r;
    g = (g > SW3D_BYTE_MASK) ? SW3D_BYTE_MASK : g;
    b = (b > SW3D_BYTE_MASK) ? SW3D_BYTE_MASK : b;

    if (depth > SW3D_FOG_START) {
        float t = (depth - SW3D_FOG_START) / (SW3D_FOG_END - SW3D_FOG_START);
        t = (t < SW3D_F32_ZERO) ? SW3D_F32_ZERO : ((t > SW3D_FOG_MAX) ? SW3D_FOG_MAX : t);
        float inv_t = SW3D_F32_ONE - t;
        uint32_t fr = (SW3D_COLOR_FOG >> SW3D_BYTE_SHIFT_RED) & SW3D_BYTE_MASK;
        uint32_t fg = (SW3D_COLOR_FOG >> SW3D_BYTE_SHIFT_GREEN) & SW3D_BYTE_MASK;
        uint32_t fb = SW3D_COLOR_FOG & SW3D_BYTE_MASK;
        r = (uint32_t)((float)r * inv_t + (float)fr * t);
        g = (uint32_t)((float)g * inv_t + (float)fg * t);
        b = (uint32_t)((float)b * inv_t + (float)fb * t);
    }
    return SW3D_COLOR_OPAQUE_MASK | (r << SW3D_BYTE_SHIFT_RED) | (g << SW3D_BYTE_SHIFT_GREEN) | b;
}

void sw3d_raster_draw_triangle(
    Sw3dTarget *target,
    const Sw3dVertex *v0,
    const Sw3dVertex *v1,
    const Sw3dVertex *v2,
    uint32_t color)
{
    if (target == NULL || v0 == NULL || v1 == NULL || v2 == NULL) {
        return;
    }
    const Sw3dVertex *tv0 = v0;
    const Sw3dVertex *tv1 = v1;
    const Sw3dVertex *tv2 = v2;
    float area = (v1->sx - v0->sx) * (v2->sy - v0->sy) - (v1->sy - v0->sy) * (v2->sx - v0->sx);
    if (fabsf(area) < SW3D_F32_EPSILON) {
        return;
    }
    if (area < SW3D_F32_ZERO) {
        tv1 = v2;
        tv2 = v1;
        area = -area;
    }
    float inv_area = SW3D_F32_ONE / area;
    uint32_t w = sw3d_target_get_width(target);
    uint32_t h = sw3d_target_get_height(target);
    uint32_t *pixels = sw3d_target_get_pixels(target);
    float *depth_buffer = sw3d_target_get_depth_buffer(target);

    float min_x = fminf(tv0->sx, fminf(tv1->sx, tv2->sx));
    float max_x = fmaxf(tv0->sx, fmaxf(tv1->sx, tv2->sx));
    float min_y = fminf(tv0->sy, fminf(tv1->sy, tv2->sy));
    float max_y = fmaxf(tv0->sy, fmaxf(tv1->sy, tv2->sy));

    int32_t x0 = (int32_t)min_x, x1 = (int32_t)max_x + (int32_t)U32_ONE;
    int32_t y0 = (int32_t)min_y, y1 = (int32_t)max_y + (int32_t)U32_ONE;
    x0 = (x0 < I32_ZERO) ? I32_ZERO : x0;
    y0 = (y0 < I32_ZERO) ? I32_ZERO : y0;
    x1 = (x1 > (int32_t)w) ? (int32_t)w : x1;
    y1 = (y1 > (int32_t)h) ? (int32_t)h : y1;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    for (int32_t py = y0; py < y1; py++) {
        float fpy = (float)py + SW3D_HALF_FACTOR;
        uint32_t row_idx = (uint32_t)py * w;
        for (int32_t px = x0; px < x1; px++) {
            float fpx = (float)px + SW3D_HALF_FACTOR;
            float w0 = ((tv1->sy - tv2->sy) * (fpx - tv2->sx) + (tv2->sx - tv1->sx) * (fpy - tv2->sy)) * inv_area;
            float w1 = ((tv2->sy - tv0->sy) * (fpx - tv2->sx) + (tv0->sx - tv2->sx) * (fpy - tv2->sy)) * inv_area;
            float w2 = SW3D_F32_ONE - w0 - w1;
            if (w0 >= SW3D_F32_ZERO && w1 >= SW3D_F32_ZERO && w2 >= SW3D_F32_ZERO) {
                float inv_z = w0 * tv0->inv_z + w1 * tv1->inv_z + w2 * tv2->inv_z;
                uint32_t p_idx = row_idx + (uint32_t)px;
                if (inv_z > depth_buffer[p_idx]) {
                    depth_buffer[p_idx] = inv_z;
                    pixels[p_idx] = color;
                }
            }
        }
    }
}

void sw3d_raster_draw_polygon_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    const Vec3 *world_verts,
    uint32_t vert_count,
    uint32_t color,
    Vec3 normal,
    Vec3 light_dir)
{
    if (target == NULL || cam == NULL || world_verts == NULL || vert_count < SW3D_VERT_PER_TRI) {
        return;
    }
    float dot_light = vec3_dot(normal, light_dir);
    float lf = SW3D_LIGHT_AMBIENT + SW3D_LIGHT_DIFFUSE * ((dot_light > SW3D_F32_ZERO) ? dot_light : SW3D_F32_ZERO);

    for (uint32_t i = U32_ONE; i + U32_ONE < vert_count; i += U32_ONE) {
        Vec3 tri_cam[SW3D_VERT_PER_TRI] = {
            sw3d_camera_transform_point(cam, world_verts[SW3D_INDEX_0]),
            sw3d_camera_transform_point(cam, world_verts[i]),
            sw3d_camera_transform_point(cam, world_verts[i + U32_ONE])
        };

        Vec3 clipped[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI];
        uint32_t clip_count = U32_ZERO;
        sw3d_clip_triangle_near_plane(tri_cam, SW3D_NEAR_PLANE, clipped, &clip_count);

        for (uint32_t c = U32_ZERO; c < clip_count; c += U32_ONE) {
            float c_depth = (clipped[c][SW3D_INDEX_0].z + clipped[c][SW3D_INDEX_1].z + clipped[c][SW3D_INDEX_2].z) / (float)SW3D_VERT_PER_TRI;
            uint32_t final_color = apply_lighting_and_fog(color, lf, c_depth);
            Sw3dVertex v0, v1, v2;
            if (sw3d_camera_project_point(cam, clipped[c][SW3D_INDEX_0], &v0) &&
                sw3d_camera_project_point(cam, clipped[c][SW3D_INDEX_1], &v1) &&
                sw3d_camera_project_point(cam, clipped[c][SW3D_INDEX_2], &v2)) {
                sw3d_raster_draw_triangle(target, &v0, &v1, &v2, final_color);
            }
        }
    }
}

void sw3d_raster_draw_box_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    Vec3 center,
    Vec3 size,
    uint32_t color,
    Vec3 light_dir)
{
    if (target == NULL || cam == NULL) {
        return;
    }
    float hx = size.x * SW3D_HALF_FACTOR;
    float hy = size.y * SW3D_HALF_FACTOR;
    float hz = size.z * SW3D_HALF_FACTOR;

    Vec3 corners[SW3D_BOX_VERT_COUNT] = {
        {center.x - hx, center.y - hy, center.z - hz},
        {center.x + hx, center.y - hy, center.z - hz},
        {center.x + hx, center.y + hy, center.z - hz},
        {center.x - hx, center.y + hy, center.z - hz},
        {center.x - hx, center.y - hy, center.z + hz},
        {center.x + hx, center.y - hy, center.z + hz},
        {center.x + hx, center.y + hy, center.z + hz},
        {center.x - hx, center.y + hy, center.z + hz}
    };

    Vec3 f_top[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_3], corners[SW3D_INDEX_2], corners[SW3D_INDEX_6], corners[SW3D_INDEX_7]};
    sw3d_raster_draw_polygon_3d(target, cam, f_top, SW3D_VERT_PER_QUAD, color, vec3_create(SW3D_F32_ZERO, SW3D_F32_ONE, SW3D_F32_ZERO), light_dir);

    Vec3 f_bot[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_4], corners[SW3D_INDEX_5], corners[SW3D_INDEX_1], corners[SW3D_INDEX_0]};
    sw3d_raster_draw_polygon_3d(target, cam, f_bot, SW3D_VERT_PER_QUAD, color, vec3_create(SW3D_F32_ZERO, -SW3D_F32_ONE, SW3D_F32_ZERO), light_dir);

    Vec3 f_north[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_5], corners[SW3D_INDEX_4], corners[SW3D_INDEX_7], corners[SW3D_INDEX_6]};
    sw3d_raster_draw_polygon_3d(target, cam, f_north, SW3D_VERT_PER_QUAD, color, vec3_create(SW3D_F32_ZERO, SW3D_F32_ZERO, SW3D_F32_ONE), light_dir);

    Vec3 f_south[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_0], corners[SW3D_INDEX_1], corners[SW3D_INDEX_2], corners[SW3D_INDEX_3]};
    sw3d_raster_draw_polygon_3d(target, cam, f_south, SW3D_VERT_PER_QUAD, color, vec3_create(SW3D_F32_ZERO, SW3D_F32_ZERO, -SW3D_F32_ONE), light_dir);

    Vec3 f_east[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_1], corners[SW3D_INDEX_5], corners[SW3D_INDEX_6], corners[SW3D_INDEX_2]};
    sw3d_raster_draw_polygon_3d(target, cam, f_east, SW3D_VERT_PER_QUAD, color, vec3_create(SW3D_F32_ONE, SW3D_F32_ZERO, SW3D_F32_ZERO), light_dir);

    Vec3 f_west[SW3D_VERT_PER_QUAD] = {corners[SW3D_INDEX_4], corners[SW3D_INDEX_0], corners[SW3D_INDEX_3], corners[SW3D_INDEX_7]};
    sw3d_raster_draw_polygon_3d(target, cam, f_west, SW3D_VERT_PER_QUAD, color, vec3_create(-SW3D_F32_ONE, SW3D_F32_ZERO, SW3D_F32_ZERO), light_dir);
}

void sw3d_raster_draw_shadow_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    Vec3 center,
    float rad_x,
    float rad_z)
{
    if (target == NULL || cam == NULL) {
        return;
    }
    Vec3 ring[SW3D_SHADOW_SEGS];
    float step = (SW3D_F32_TWO * SW3D_PI) / (float)SW3D_SHADOW_SEGS;
    for (uint32_t i = U32_ZERO; i < SW3D_SHADOW_SEGS; i += U32_ONE) {
        float angle = (float)i * step;
        ring[i].x = center.x + cosf(angle) * rad_x;
        ring[i].y = SW3D_SHADOW_GROUND_Y;
        ring[i].z = center.z + sinf(angle) * rad_z;
    }
    sw3d_raster_draw_polygon_3d(target, cam, ring, SW3D_SHADOW_SEGS, SW3D_SHADOW_COLOR, vec3_create(SW3D_F32_ZERO, SW3D_F32_ONE, SW3D_F32_ZERO), vec3_create(SW3D_F32_ZERO, SW3D_F32_ONE, SW3D_F32_ZERO));
}
