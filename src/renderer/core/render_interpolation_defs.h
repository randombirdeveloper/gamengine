#ifndef RENDERER_CORE_RENDER_INTERPOLATION_DEFS_H
#define RENDERER_CORE_RENDER_INTERPOLATION_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_defs.h"
#include "math/math_defs.h"
#include "memory/allocator.h"

#define RENDER_INTERPOLATION_DEFAULT_CAPACITY (128U)
#define RENDER_INTERPOLATION_GROWTH_FACTOR (2U)
#define RENDER_INTERPOLATION_SZ_ZERO (0U)
#define RENDER_INTERPOLATION_SZ_ONE (1U)
#define RENDER_INTERPOLATION_U32_ZERO (0U)
#define RENDER_INTERPOLATION_U32_ONE (1U)
#define RENDER_INTERPOLATION_MEMSET_ZERO (0)
#define RENDER_INTERPOLATION_F32_ZERO (0.0f)
#define RENDER_INTERPOLATION_F32_ONE (1.0f)

typedef struct RenderInterpolationSlot {
    EntityId entity;
    Transform3D prev_pose;
    Transform3D curr_pose;
    bool is_active;
} RenderInterpolationSlot;

typedef struct RenderInterpolation {
    Allocator *allocator;
    RenderInterpolationSlot *slots;
    size_t capacity;
    size_t active_count;
} RenderInterpolation;

#endif
