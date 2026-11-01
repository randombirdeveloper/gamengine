#include "renderer/sw3d/sw3d_target.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "renderer/sw3d/sw3d_defs.h"

EngineResult sw3d_target_alloc(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    Sw3dTarget *target)
{
    if (allocator == NULL || target == NULL || width == U32_ZERO || height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    target->width = width;
    target->height = height;

    size_t pixel_bytes = (size_t)width * (size_t)height * sizeof(uint32_t);
    EngineResult res = allocator_alloc_zeroed(allocator, pixel_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&target->pixels);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    size_t depth_bytes = (size_t)width * (size_t)height * sizeof(float);
    res = allocator_alloc_zeroed(allocator, depth_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&target->depth_buffer);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, target->pixels, pixel_bytes));
        target->pixels = NULL;
        return res;
    }
    return ENGINE_RESULT_OK;
}

EngineResult sw3d_target_free(
    Allocator *allocator,
    Sw3dTarget *target)
{
    if (allocator == NULL || target == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t pixel_bytes = (size_t)target->width * (size_t)target->height * sizeof(uint32_t);
    size_t depth_bytes = (size_t)target->width * (size_t)target->height * sizeof(float);
    if (target->pixels != NULL) {
        engine_result_ignore(allocator_free(allocator, target->pixels, pixel_bytes));
        target->pixels = NULL;
    }
    if (target->depth_buffer != NULL) {
        engine_result_ignore(allocator_free(allocator, target->depth_buffer, depth_bytes));
        target->depth_buffer = NULL;
    }
    target->width = U32_ZERO;
    target->height = U32_ZERO;
    return ENGINE_RESULT_OK;
}

void sw3d_target_init(
    Sw3dTarget *target,
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height)
{
    if (target == NULL) {
        return;
    }
    target->pixels = pixels;
    target->depth_buffer = depth_buffer;
    target->width = width;
    target->height = height;
}

void sw3d_target_clear(
    Sw3dTarget *target,
    float horizon_y,
    uint32_t sky_top,
    uint32_t sky_bottom,
    uint32_t floor_col)
{
    if (target == NULL || target->pixels == NULL || target->depth_buffer == NULL) {
        return;
    }
    uint32_t w = target->width;
    uint32_t h = target->height;
    int32_t h_clamp = (int32_t)horizon_y;
    h_clamp = (h_clamp < I32_ZERO) ? I32_ZERO : ((h_clamp > (int32_t)h) ? (int32_t)h : h_clamp);

    size_t total_pixels = (size_t)w * (size_t)h;
    memset(target->depth_buffer, (int)U32_ZERO, total_pixels * sizeof(float));

    uint32_t tr = (sky_top >> SW3D_BYTE_SHIFT_RED) & SW3D_BYTE_MASK;
    uint32_t tg = (sky_top >> SW3D_BYTE_SHIFT_GREEN) & SW3D_BYTE_MASK;
    uint32_t tb = sky_top & SW3D_BYTE_MASK;
    uint32_t br = (sky_bottom >> SW3D_BYTE_SHIFT_RED) & SW3D_BYTE_MASK;
    uint32_t bg = (sky_bottom >> SW3D_BYTE_SHIFT_GREEN) & SW3D_BYTE_MASK;
    uint32_t bb = sky_bottom & SW3D_BYTE_MASK;

    for (uint32_t y = U32_ZERO; y < (uint32_t)h_clamp; y += U32_ONE) {
        float t = (h_clamp > I32_ZERO) ? ((float)y / (float)h_clamp) : SW3D_F32_ZERO;
        float inv_t = SW3D_F32_ONE - t;
        uint32_t r = (uint32_t)((float)tr * inv_t + (float)br * t);
        uint32_t g = (uint32_t)((float)tg * inv_t + (float)bg * t);
        uint32_t b = (uint32_t)((float)tb * inv_t + (float)bb * t);
        uint32_t col = SW3D_COLOR_OPAQUE_MASK | (r << SW3D_BYTE_SHIFT_RED) | (g << SW3D_BYTE_SHIFT_GREEN) | b;
        uint32_t row = y * w;
        for (uint32_t x = U32_ZERO; x < w; x += U32_ONE) {
            target->pixels[row + x] = col;
        }
    }
    for (uint32_t y = (uint32_t)h_clamp; y < h; y += U32_ONE) {
        uint32_t row = y * w;
        for (uint32_t x = U32_ZERO; x < w; x += U32_ONE) {
            target->pixels[row + x] = floor_col;
        }
    }
}

uint32_t *sw3d_target_get_pixels(Sw3dTarget *target) {
    return (target != NULL) ? target->pixels : NULL;
}

float *sw3d_target_get_depth_buffer(Sw3dTarget *target) {
    return (target != NULL) ? target->depth_buffer : NULL;
}

uint32_t sw3d_target_get_width(const Sw3dTarget *target) {
    return (target != NULL) ? target->width : U32_ZERO;
}

uint32_t sw3d_target_get_height(const Sw3dTarget *target) {
    return (target != NULL) ? target->height : U32_ZERO;
}

void sw3d_target_blit_scaled(
    const Sw3dTarget *target,
    uint32_t *dst_pixels,
    uint32_t dst_w,
    uint32_t dst_h)
{
    if (target == NULL || target->pixels == NULL || dst_pixels == NULL || dst_w == U32_ZERO || dst_h == U32_ZERO) {
        return;
    }
    uint32_t src_w = target->width;
    uint32_t src_h = target->height;
    for (uint32_t dy = U32_ZERO; dy < dst_h; dy += U32_ONE) {
        uint32_t sy = (dy * src_h) / dst_h;
        uint32_t src_row = sy * src_w;
        uint32_t dst_row = dy * dst_w;
        for (uint32_t dx = U32_ZERO; dx < dst_w; dx += U32_ONE) {
            uint32_t sx = (dx * src_w) / dst_w;
            dst_pixels[dst_row + dx] = target->pixels[src_row + sx];
        }
    }
}
