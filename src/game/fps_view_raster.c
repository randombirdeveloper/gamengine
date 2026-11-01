#include "game/fps_view_raster.h"
#include <math.h>
#include "core/core_defs.h"

static uint32_t apply_lighting_and_fog(uint32_t base_color, float light_factor, float depth)
{
    float lf = (light_factor < FPS_VIEW_LIGHT_MIN) ? FPS_VIEW_LIGHT_MIN : ((light_factor > FPS_VIEW_LIGHT_MAX) ? FPS_VIEW_LIGHT_MAX : light_factor);
    uint32_t r = (uint32_t)(((float)((base_color >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK) * lf));
    uint32_t g = (uint32_t)(((float)((base_color >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK) * lf));
    uint32_t b = (uint32_t)(((float)(base_color & FPS_VIEW_BYTE_MASK) * lf));
    r = (r > FPS_VIEW_BYTE_MASK) ? FPS_VIEW_BYTE_MASK : r;
    g = (g > FPS_VIEW_BYTE_MASK) ? FPS_VIEW_BYTE_MASK : g;
    b = (b > FPS_VIEW_BYTE_MASK) ? FPS_VIEW_BYTE_MASK : b;

    if (depth > FPS_VIEW_FOG_START) {
        float t = (depth - FPS_VIEW_FOG_START) / (FPS_VIEW_FOG_END - FPS_VIEW_FOG_START);
        t = (t < FPS_VIEW_F32_ZERO) ? FPS_VIEW_F32_ZERO : ((t > FPS_VIEW_FOG_MAX) ? FPS_VIEW_FOG_MAX : t);
        float inv_t = FPS_VIEW_F32_ONE - t;
        uint32_t fr = (FPS_VIEW_COLOR_FOG >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK;
        uint32_t fg = (FPS_VIEW_COLOR_FOG >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK;
        uint32_t fb = FPS_VIEW_COLOR_FOG & FPS_VIEW_BYTE_MASK;
        r = (uint32_t)((float)r * inv_t + (float)fr * t);
        g = (uint32_t)((float)g * inv_t + (float)fg * t);
        b = (uint32_t)((float)b * inv_t + (float)fb * t);
    }
    return FPS_VIEW_COLOR_OPAQUE_MASK | (r << FPS_VIEW_BYTE_SHIFT_RED) | (g << FPS_VIEW_BYTE_SHIFT_GREEN) | b;
}

void fps_view_raster_clear(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    float pitch_degrees)
{
    if (pixels == NULL || depth_buffer == NULL || width == U32_ZERO || height == U32_ZERO) {
        return;
    }
    float horizon_y = (float)height * FPS_VIEW_HALF_FACTOR + pitch_degrees * FPS_VIEW_HORIZON_FACTOR;
    int32_t h_clamp = (int32_t)horizon_y;
    h_clamp = (h_clamp < I32_ZERO) ? I32_ZERO : ((h_clamp > (int32_t)height) ? (int32_t)height : h_clamp);

    for (uint32_t y = U32_ZERO; y < (uint32_t)h_clamp; y += U32_ONE) {
        float f = (float)y / ((float)h_clamp + FPS_VIEW_F32_ONE);
        uint32_t col = (f < FPS_VIEW_HALF_FACTOR) ? FPS_VIEW_COLOR_SKY_TOP : FPS_VIEW_COLOR_SKY_BOTTOM;
        uint32_t row_idx = y * width;
        for (uint32_t x = U32_ZERO; x < width; x += U32_ONE) {
            pixels[row_idx + x] = col;
            depth_buffer[row_idx + x] = FPS_VIEW_DEPTH_MAX;
        }
    }
    for (uint32_t y = (uint32_t)h_clamp; y < height; y += U32_ONE) {
        uint32_t row_idx = y * width;
        float dist_row = (float)(height - y) / ((float)(height - (uint32_t)h_clamp) + FPS_VIEW_F32_ONE);
        for (uint32_t x = U32_ZERO; x < width; x += U32_ONE) {
            uint32_t cell = (x / FPS_VIEW_GRID_DIV_X + y / FPS_VIEW_GRID_DIV_Y) % FPS_VIEW_GRID_MOD;
            pixels[row_idx + x] = (cell == U32_ZERO) ? FPS_VIEW_COLOR_FLOOR_A : FPS_VIEW_COLOR_FLOOR_B;
            float z_est = FPS_VIEW_F32_ONE / (dist_row + FPS_VIEW_Z_EST_OFFSET) * FPS_VIEW_Z_EST_SCALE;
            depth_buffer[row_idx + x] = z_est;
        }
    }
}

FpsViewProjVertex fps_view_raster_project(
    const FpsViewCamera *cam,
    Vec3 world_pos)
{
    FpsViewProjVertex res = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, false};
    if (cam == NULL || cam->width == U32_ZERO || cam->height == U32_ZERO) {
        return res;
    }
    float dx = world_pos.x - cam->position.x;
    float dy = world_pos.y - cam->position.y;
    float dz = world_pos.z - cam->position.z;

    float yaw_rad = cam->yaw_degrees * FPS_VIEW_DEG_TO_RAD;
    float cos_y = cosf(yaw_rad);
    float sin_y = sinf(yaw_rad);
    float x1 = dx * cos_y - dz * sin_y;
    float z1 = dx * sin_y + dz * cos_y;

    float pitch_rad = cam->pitch_degrees * FPS_VIEW_DEG_TO_RAD;
    float cos_p = cosf(pitch_rad);
    float sin_p = sinf(pitch_rad);
    float y2 = dy * cos_p - z1 * sin_p;
    float z2 = dy * sin_p + z1 * cos_p;

    if (z2 <= FPS_VIEW_DEPTH_NEAR_PLANE) {
        return res;
    }
    float inv_z = FPS_VIEW_F32_ONE / z2;
    res.sx = ((float)cam->width * FPS_VIEW_HALF_FACTOR) + (x1 * inv_z * cam->focal_length);
    res.sy = ((float)cam->height * FPS_VIEW_HALF_FACTOR) - (y2 * inv_z * cam->focal_length);
    res.sz = z2;
    res.valid = true;
    return res;
}

static void draw_triangle_depth(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    const FpsViewProjVertex *p0,
    const FpsViewProjVertex *p1,
    const FpsViewProjVertex *p2,
    uint32_t color)
{
    float min_x = fminf(p0->sx, fminf(p1->sx, p2->sx));
    float max_x = fmaxf(p0->sx, fmaxf(p1->sx, p2->sx));
    float min_y = fminf(p0->sy, fminf(p1->sy, p2->sy));
    float max_y = fmaxf(p0->sy, fmaxf(p1->sy, p2->sy));

    int32_t x0 = (int32_t)min_x, x1 = (int32_t)max_x + (int32_t)U32_ONE;
    int32_t y0 = (int32_t)min_y, y1 = (int32_t)max_y + (int32_t)U32_ONE;
    x0 = (x0 < I32_ZERO) ? I32_ZERO : x0;
    y0 = (y0 < I32_ZERO) ? I32_ZERO : y0;
    x1 = (x1 > (int32_t)width) ? (int32_t)width : x1;
    y1 = (y1 > (int32_t)height) ? (int32_t)height : y1;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    float denom = (p1->sy - p2->sy) * (p0->sx - p2->sx) + (p2->sx - p1->sx) * (p0->sy - p2->sy);
    if (fabsf(denom) < FPS_VIEW_F32_EPSILON) {
        return;
    }
    float inv_denom = FPS_VIEW_F32_ONE / denom;

    for (int32_t py = y0; py < y1; py++) {
        float fpy = (float)py + FPS_VIEW_HALF_FACTOR;
        uint32_t row_idx = (uint32_t)py * width;
        for (int32_t px = x0; px < x1; px++) {
            float fpx = (float)px + FPS_VIEW_HALF_FACTOR;
            float w0 = ((p1->sy - p2->sy) * (fpx - p2->sx) + (p2->sx - p1->sx) * (fpy - p2->sy)) * inv_denom;
            float w1 = ((p2->sy - p0->sy) * (fpx - p2->sx) + (p0->sx - p2->sx) * (fpy - p2->sy)) * inv_denom;
            float w2 = FPS_VIEW_F32_ONE - w0 - w1;
            if (w0 >= FPS_VIEW_F32_ZERO && w1 >= FPS_VIEW_F32_ZERO && w2 >= FPS_VIEW_F32_ZERO) {
                float z = w0 * p0->sz + w1 * p1->sz + w2 * p2->sz;
                uint32_t pixel_idx = row_idx + (uint32_t)px;
                if (z > FPS_VIEW_DEPTH_NEAR_PLANE && z < depth_buffer[pixel_idx]) {
                    depth_buffer[pixel_idx] = z;
                    pixels[pixel_idx] = color;
                }
            }
        }
    }
}

void fps_view_raster_draw_quad_depth(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    const FpsViewProjVertex *v0,
    const FpsViewProjVertex *v1,
    const FpsViewProjVertex *v2,
    const FpsViewProjVertex *v3,
    uint32_t color,
    float normal_dot_light)
{
    if (pixels == NULL || depth_buffer == NULL || v0 == NULL || v1 == NULL || v2 == NULL || v3 == NULL) {
        return;
    }
    if (!v0->valid && !v1->valid && !v2->valid && !v3->valid) {
        return;
    }
    float avg_depth = (v0->sz + v1->sz + v2->sz + v3->sz) * FPS_VIEW_HALF_FACTOR * FPS_VIEW_HALF_FACTOR;
    float light_factor = FPS_VIEW_LIGHT_AMBIENT + FPS_VIEW_LIGHT_DIFFUSE * ((normal_dot_light > FPS_VIEW_F32_ZERO) ? normal_dot_light : FPS_VIEW_F32_ZERO);
    uint32_t final_color = apply_lighting_and_fog(color, light_factor, avg_depth);

    if (v0->valid && v1->valid && v2->valid) {
        draw_triangle_depth(pixels, depth_buffer, width, height, v0, v1, v2, final_color);
    }
    if (v0->valid && v2->valid && v3->valid) {
        draw_triangle_depth(pixels, depth_buffer, width, height, v0, v2, v3, final_color);
    }
}

void fps_view_raster_draw_box(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 center,
    Vec3 size,
    uint32_t color)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL) {
        return;
    }
    float hx = size.x * FPS_VIEW_HALF_FACTOR;
    float hy = size.y * FPS_VIEW_HALF_FACTOR;
    float hz = size.z * FPS_VIEW_HALF_FACTOR;

    Vec3 corners[BYTE_BIT_COUNT] = {
        {center.x - hx, center.y - hy, center.z - hz},
        {center.x + hx, center.y - hy, center.z - hz},
        {center.x + hx, center.y + hy, center.z - hz},
        {center.x - hx, center.y + hy, center.z - hz},
        {center.x - hx, center.y - hy, center.z + hz},
        {center.x + hx, center.y - hy, center.z + hz},
        {center.x + hx, center.y + hy, center.z + hz},
        {center.x - hx, center.y + hy, center.z + hz}
    };
    FpsViewProjVertex proj[BYTE_BIT_COUNT];
    for (uint32_t i = U32_ZERO; i < BYTE_BIT_COUNT; i += U32_ONE) {
        proj[i] = fps_view_raster_project(cam, corners[i]);
    }

    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_0], &proj[FPS_VIEW_CORN_1], &proj[FPS_VIEW_CORN_2], &proj[FPS_VIEW_CORN_3], color, FPS_VIEW_FACE_LIGHT_BACK);
    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_5], &proj[FPS_VIEW_CORN_4], &proj[FPS_VIEW_CORN_7], &proj[FPS_VIEW_CORN_6], color, FPS_VIEW_FACE_LIGHT_FRONT);
    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_4], &proj[FPS_VIEW_CORN_0], &proj[FPS_VIEW_CORN_3], &proj[FPS_VIEW_CORN_7], color, FPS_VIEW_FACE_LIGHT_LEFT);
    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_1], &proj[FPS_VIEW_CORN_5], &proj[FPS_VIEW_CORN_6], &proj[FPS_VIEW_CORN_2], color, FPS_VIEW_FACE_LIGHT_RIGHT);
    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_3], &proj[FPS_VIEW_CORN_2], &proj[FPS_VIEW_CORN_6], &proj[FPS_VIEW_CORN_7], color, FPS_VIEW_F32_ONE);
    fps_view_raster_draw_quad_depth(pixels, depth_buffer, cam->width, cam->height, &proj[FPS_VIEW_CORN_4], &proj[FPS_VIEW_CORN_5], &proj[FPS_VIEW_CORN_1], &proj[FPS_VIEW_CORN_0], color, FPS_VIEW_FACE_LIGHT_BOTTOM);
}

void fps_view_raster_draw_shadow(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 center,
    float rad_x,
    float rad_z)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL) {
        return;
    }
    Vec3 ground_pos = center;
    ground_pos.y = FPS_VIEW_SHADOW_GROUND_Y;
    FpsViewProjVertex c = fps_view_raster_project(cam, ground_pos);
    if (!c.valid || c.sz <= FPS_VIEW_DEPTH_NEAR_PLANE) {
        return;
    }
    float scale = cam->focal_length / c.sz;
    int32_t srx = (int32_t)(rad_x * scale);
    int32_t srz = (int32_t)(rad_z * scale);
    srx = (srx < FPS_VIEW_SHADOW_MIN_RAD) ? FPS_VIEW_SHADOW_MIN_RAD : ((srx > FPS_VIEW_SHADOW_MAX_RAD) ? FPS_VIEW_SHADOW_MAX_RAD : srx);
    srz = (srz < FPS_VIEW_SHADOW_MIN_RAD) ? FPS_VIEW_SHADOW_MIN_RAD : ((srz > FPS_VIEW_SHADOW_MAX_RAD) ? FPS_VIEW_SHADOW_MAX_RAD : srz);

    int32_t cx = (int32_t)c.sx;
    int32_t cy = (int32_t)c.sy;
    int32_t y0 = (cy - srz < I32_ZERO) ? I32_ZERO : (cy - srz);
    int32_t y1 = (cy + srz >= (int32_t)cam->height) ? (int32_t)cam->height - (int32_t)U32_ONE : (cy + srz);
    int32_t x0 = (cx - srx < I32_ZERO) ? I32_ZERO : (cx - srx);
    int32_t x1 = (cx + srx >= (int32_t)cam->width) ? (int32_t)cam->width - (int32_t)U32_ONE : (cx + srx);

    float inv_rx2 = FPS_VIEW_F32_ONE / ((float)srx * (float)srx);
    float inv_rz2 = FPS_VIEW_F32_ONE / ((float)srz * (float)srz);

    for (int32_t py = y0; py <= y1; py++) {
        float dy = (float)(py - cy);
        float dy2 = dy * dy * inv_rz2;
        if (dy2 > FPS_VIEW_F32_ONE) {
            continue;
        }
        uint32_t row_idx = (uint32_t)py * cam->width;
        for (int32_t px = x0; px <= x1; px++) {
            float dx = (float)(px - cx);
            float d2 = dx * dx * inv_rx2 + dy2;
            if (d2 <= FPS_VIEW_F32_ONE) {
                uint32_t idx = row_idx + (uint32_t)px;
                if (c.sz <= depth_buffer[idx] + FPS_VIEW_SHADOW_DEPTH_BIAS) {
                    float factor = FPS_VIEW_SHADOW_FACTOR_BASE + FPS_VIEW_SHADOW_FACTOR_RANGE * d2;
                    uint32_t p = pixels[idx];
                    uint32_t r = (uint32_t)((float)((p >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK) * factor);
                    uint32_t g = (uint32_t)((float)((p >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK) * factor);
                    uint32_t b = (uint32_t)((float)(p & FPS_VIEW_BYTE_MASK) * factor);
                    pixels[idx] = FPS_VIEW_COLOR_OPAQUE_MASK | (r << FPS_VIEW_BYTE_SHIFT_RED) | (g << FPS_VIEW_BYTE_SHIFT_GREEN) | b;
                }
            }
        }
    }
}