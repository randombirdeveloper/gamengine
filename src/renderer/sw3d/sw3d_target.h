#ifndef RENDERER_SW3D_SW3D_TARGET_H
#define RENDERER_SW3D_SW3D_TARGET_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct Sw3dTarget {
    uint32_t *pixels;
    float *depth_buffer;
    uint32_t width;
    uint32_t height;
} Sw3dTarget;

ENGINE_NODISCARD EngineResult sw3d_target_alloc(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    Sw3dTarget *target);

EngineResult sw3d_target_free(
    Allocator *allocator,
    Sw3dTarget *target);

void sw3d_target_init(
    Sw3dTarget *target,
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height);

void sw3d_target_clear(
    Sw3dTarget *target,
    float horizon_y,
    uint32_t sky_top,
    uint32_t sky_bottom,
    uint32_t floor_col);

ENGINE_NODISCARD uint32_t *sw3d_target_get_pixels(
    Sw3dTarget *target);

ENGINE_NODISCARD float *sw3d_target_get_depth_buffer(
    Sw3dTarget *target);

ENGINE_NODISCARD uint32_t sw3d_target_get_width(
    const Sw3dTarget *target);

ENGINE_NODISCARD uint32_t sw3d_target_get_height(
    const Sw3dTarget *target);

void sw3d_target_blit_scaled(
    const Sw3dTarget *target,
    uint32_t *dst_pixels,
    uint32_t dst_w,
    uint32_t dst_h);

#endif
