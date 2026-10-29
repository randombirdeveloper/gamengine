#include "renderer/passes_2d/sprite_component.h"

ENGINE_NODISCARD EngineResult sprite_component_init(Sprite2DComponent *comp)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->texture = RHI_TEXTURE_HANDLE_INVALID;
    comp->size = vec2_create(SPRITE_DEFAULT_SIZE, SPRITE_DEFAULT_SIZE);
    comp->pivot = vec2_create(SPRITE_FLOAT_HALF, SPRITE_FLOAT_HALF);
    comp->uv_min = vec2_create(SPRITE_FLOAT_ZERO, SPRITE_FLOAT_ZERO);
    comp->uv_max = vec2_create(SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE);
    comp->color_tint = vec4_create(SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE);
    comp->layer = SPRITE_DEFAULT_LAYER;
    comp->visible = true;
    comp->flip_x = false;
    comp->flip_y = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_component_set_region(
    Sprite2DComponent *comp,
    float u_min,
    float v_min,
    float u_max,
    float v_max)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->uv_min = vec2_create(u_min, v_min);
    comp->uv_max = vec2_create(u_max, v_max);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_component_set_size(
    Sprite2DComponent *comp,
    float width,
    float height)
{
    if (comp == NULL || width < SPRITE_FLOAT_ZERO || height < SPRITE_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->size = vec2_create(width, height);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_component_set_pivot(
    Sprite2DComponent *comp,
    float pivot_x,
    float pivot_y)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->pivot = vec2_create(pivot_x, pivot_y);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_component_set_tint(
    Sprite2DComponent *comp,
    Vec4 tint)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->color_tint = tint;
    return ENGINE_RESULT_OK;
}

static void sprite_component_get_corners(
    const Sprite2DComponent *comp,
    Vec3 out_corners[SPRITE_VERTICES_PER_QUAD])
{
    float min_x = -comp->pivot.x * comp->size.x;
    float max_x = (SPRITE_FLOAT_ONE - comp->pivot.x) * comp->size.x;
    float min_y = -comp->pivot.y * comp->size.y;
    float max_y = (SPRITE_FLOAT_ONE - comp->pivot.y) * comp->size.y;

    out_corners[SPRITE_CORNER_0] = vec3_create(min_x, min_y, SPRITE_FLOAT_ZERO);
    out_corners[SPRITE_CORNER_1] = vec3_create(max_x, min_y, SPRITE_FLOAT_ZERO);
    out_corners[SPRITE_CORNER_2] = vec3_create(max_x, max_y, SPRITE_FLOAT_ZERO);
    out_corners[SPRITE_CORNER_3] = vec3_create(min_x, max_y, SPRITE_FLOAT_ZERO);
}

ENGINE_NODISCARD EngineResult sprite_component_compute_bounds(
    const Sprite2DComponent *comp,
    const Transform3D *transform,
    AABB3 *out_bounds)
{
    if (comp == NULL || transform == NULL || out_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 corners[SPRITE_VERTICES_PER_QUAD];
    sprite_component_get_corners(comp, corners);

    Vec3 p0 = transform3d_transform_point(transform, corners[SPRITE_CORNER_0]);
    Vec3 p1 = transform3d_transform_point(transform, corners[SPRITE_CORNER_1]);
    Vec3 p2 = transform3d_transform_point(transform, corners[SPRITE_CORNER_2]);
    Vec3 p3 = transform3d_transform_point(transform, corners[SPRITE_CORNER_3]);

    AABB3 box = aabb3_create(p0, p0);
    box = aabb3_expand_point(box, p1);
    box = aabb3_expand_point(box, p2);
    box = aabb3_expand_point(box, p3);

    *out_bounds = box;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_component_generate_vertices(
    const Sprite2DComponent *comp,
    const Transform3D *transform,
    SpriteVertex2D out_vertices[SPRITE_VERTICES_PER_QUAD])
{
    if (comp == NULL || transform == NULL || out_vertices == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 corners[SPRITE_VERTICES_PER_QUAD];
    sprite_component_get_corners(comp, corners);

    float u0 = comp->flip_x ? comp->uv_max.x : comp->uv_min.x;
    float u1 = comp->flip_x ? comp->uv_min.x : comp->uv_max.x;
    float v0 = comp->flip_y ? comp->uv_max.y : comp->uv_min.y;
    float v1 = comp->flip_y ? comp->uv_min.y : comp->uv_max.y;

    out_vertices[SPRITE_CORNER_0].position = transform3d_transform_point(transform, corners[SPRITE_CORNER_0]);
    out_vertices[SPRITE_CORNER_0].uv = vec2_create(u0, v0);
    out_vertices[SPRITE_CORNER_0].color = comp->color_tint;

    out_vertices[SPRITE_CORNER_1].position = transform3d_transform_point(transform, corners[SPRITE_CORNER_1]);
    out_vertices[SPRITE_CORNER_1].uv = vec2_create(u1, v0);
    out_vertices[SPRITE_CORNER_1].color = comp->color_tint;

    out_vertices[SPRITE_CORNER_2].position = transform3d_transform_point(transform, corners[SPRITE_CORNER_2]);
    out_vertices[SPRITE_CORNER_2].uv = vec2_create(u1, v1);
    out_vertices[SPRITE_CORNER_2].color = comp->color_tint;

    out_vertices[SPRITE_CORNER_3].position = transform3d_transform_point(transform, corners[SPRITE_CORNER_3]);
    out_vertices[SPRITE_CORNER_3].uv = vec2_create(u0, v1);
    out_vertices[SPRITE_CORNER_3].color = comp->color_tint;

    return ENGINE_RESULT_OK;
}
