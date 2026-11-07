#include "host/host_viewport.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_camera.h"
#include "editor/editor_camera_controller.h"
#include "editor/editor_gizmo.h"
#include "editor/editor_grid.h"
#include "host/host_internal.h"
#include "math/transform3d.h"
#include "memory/memory_defs.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/passes_2d/sprite_component.h"

struct HostViewport {
    EngineHost *host;
    HostViewKind kind;
    uint32_t width;
    uint32_t height;
    uint32_t *pixels;
    size_t pixel_buffer_size;
    float camera_x;
    float camera_y;
    float camera_zoom;
    EditorGrid grid;
    EditorGizmo gizmo;
    EditorCamera editor_cam;
    EditorCameraController cam_ctrl;
    Allocator *allocator;
};

static void draw_rect_fast(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint32_t color)
{
    if (x1 < (int32_t)HOST_U32_ZERO || y1 < (int32_t)HOST_U32_ZERO ||
        x0 >= (int32_t)width || y0 >= (int32_t)height) {
        return;
    }
    if (x0 < (int32_t)HOST_U32_ZERO) { x0 = (int32_t)HOST_U32_ZERO; }
    if (y0 < (int32_t)HOST_U32_ZERO) { y0 = (int32_t)HOST_U32_ZERO; }
    if (x1 >= (int32_t)width) { x1 = (int32_t)width - (int32_t)HOST_U32_ONE; }
    if (y1 >= (int32_t)height) { y1 = (int32_t)height - (int32_t)HOST_U32_ONE; }

    for (int32_t y = y0; y <= y1; y += (int32_t)HOST_U32_ONE) {
        uint32_t *row = pixels + ((size_t)y * (size_t)width);
        for (int32_t x = x0; x <= x1; x += (int32_t)HOST_U32_ONE) {
            row[x] = color;
        }
    }
}

static void draw_scene_grid(HostViewport *vp, int32_t ox, int32_t oy)
{
    float cell_sz = (vp->grid.cell_size > HOST_F32_ZERO) ? vp->grid.cell_size : (float)HOST_GRID_SPACING;
    int32_t step = (int32_t)(cell_sz * vp->camera_zoom);
    if (step < HOST_MIN_GRID_STEP) { step = (int32_t)HOST_GRID_SPACING; }
    int32_t start_x = ox % step;
    if (start_x < (int32_t)HOST_U32_ZERO) { start_x += step; }
    for (int32_t gx = start_x; gx < (int32_t)vp->width; gx += step) {
        draw_rect_fast(vp->pixels, vp->width, vp->height, gx, (int32_t)HOST_U32_ZERO, gx, (int32_t)vp->height - (int32_t)HOST_U32_ONE, HOST_COLOR_GRID_LINE);
    }
    int32_t start_y = oy % step;
    if (start_y < (int32_t)HOST_U32_ZERO) { start_y += step; }
    for (int32_t gy = start_y; gy < (int32_t)vp->height; gy += step) {
        draw_rect_fast(vp->pixels, vp->width, vp->height, (int32_t)HOST_U32_ZERO, gy, (int32_t)vp->width - (int32_t)HOST_U32_ONE, gy, HOST_COLOR_GRID_LINE);
    }
    draw_rect_fast(vp->pixels, vp->width, vp->height, (int32_t)HOST_U32_ZERO, oy, (int32_t)vp->width - (int32_t)HOST_U32_ONE, oy, HOST_COLOR_AXIS_X);
    draw_rect_fast(vp->pixels, vp->width, vp->height, ox, (int32_t)HOST_U32_ZERO, ox, (int32_t)vp->height - (int32_t)HOST_U32_ONE, HOST_COLOR_AXIS_Y);
}

void host_viewport_update_camera_follow(HostViewport *vp, float delta_time_seconds)
{
    if (vp == NULL || vp->kind != HOST_VIEW_GAME || delta_time_seconds <= HOST_F32_ZERO) { return; }
    EngineSubsystems *sub = host_internal_get_subsystems(vp->host);
    if (sub == NULL) { return; }
    float player_x = HOST_F32_ZERO;
    if (engine_subsystems_find_player_x(sub, &player_x)) {
        float blend = HOST_F32_ONE - expf(-HOST_CAM_FOLLOW_DECAY_RATE * delta_time_seconds);
        vp->camera_x += (player_x - vp->camera_x) * blend;
    }
}

EngineResult host_viewport_create(
    EngineHost *host,
    HostViewKind kind,
    uint32_t width,
    uint32_t height,
    HostViewport **out_viewport)
{
    if (host == NULL || out_viewport == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_viewport = NULL;
    if (width < HOST_MIN_VIEWPORT_DIM || height < HOST_MIN_VIEWPORT_DIM ||
        width > HOST_MAX_VIEWPORT_DIM || height > HOST_MAX_VIEWPORT_DIM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EngineBootstrap *boot = host_internal_get_bootstrap(host);
    if (boot == NULL || boot->allocator == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = boot->allocator;

    HostViewport *vp = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(HostViewport), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&vp);
    if (engine_result_is_error(res)) { return res; }

    size_t buf_sz = (size_t)width * (size_t)height * sizeof(uint32_t);
    res = allocator_alloc_zeroed(allocator, buf_sz, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&vp->pixels);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, vp, sizeof(HostViewport)));
        return res;
    }

    vp->host = host;
    vp->kind = kind;
    vp->width = width;
    vp->height = height;
    vp->pixel_buffer_size = buf_sz;
    vp->camera_zoom = HOST_DEFAULT_ZOOM;
    vp->allocator = allocator;
    engine_result_ignore(editor_grid_init(&vp->grid, EDITOR_MODE_2D));
    engine_result_ignore(editor_grid_set_cell_size(&vp->grid, (float)HOST_GRID_SPACING));
    engine_result_ignore(editor_gizmo_init(&vp->gizmo));
    engine_result_ignore(editor_camera_init(&vp->editor_cam, EDITOR_MODE_2D));
    engine_result_ignore(editor_camera_set_viewport_size(&vp->editor_cam, (float)width, (float)height));
    engine_result_ignore(editor_camera_controller_init(&vp->cam_ctrl, &vp->editor_cam));

    *out_viewport = vp;
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_destroy(HostViewport *viewport)
{
    if (viewport == NULL) { return ENGINE_RESULT_OK; }
    Allocator *allocator = viewport->allocator;
    if (allocator != NULL) {
        if (viewport->pixels != NULL) {
            engine_result_ignore(allocator_free(allocator, viewport->pixels, viewport->pixel_buffer_size));
            viewport->pixels = NULL;
        }
        return allocator_free(allocator, viewport, sizeof(HostViewport));
    }
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_resize(
    HostViewport *viewport,
    uint32_t new_width,
    uint32_t new_height)
{
    if (viewport == NULL || new_width < HOST_MIN_VIEWPORT_DIM || new_height < HOST_MIN_VIEWPORT_DIM ||
        new_width > HOST_MAX_VIEWPORT_DIM || new_height > HOST_MAX_VIEWPORT_DIM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (viewport->width == new_width && viewport->height == new_height) { return ENGINE_RESULT_OK; }
    size_t new_sz = (size_t)new_width * (size_t)new_height * sizeof(uint32_t);
    uint32_t *new_pixels = NULL;
    EngineResult res = allocator_alloc_zeroed(viewport->allocator, new_sz, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&new_pixels);
    if (engine_result_is_error(res)) { return res; }
    if (viewport->pixels != NULL) {
        engine_result_ignore(allocator_free(viewport->allocator, viewport->pixels, viewport->pixel_buffer_size));
    }
    viewport->pixels = new_pixels;
    viewport->pixel_buffer_size = new_sz;
    viewport->width = new_width;
    viewport->height = new_height;
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_render(HostViewport *viewport, HostFrame *out_frame)
{
    if (viewport == NULL || out_frame == NULL || viewport->pixels == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }

    EcsWorld *world = host_internal_get_ecs_world(viewport->host);
    EngineSubsystems *sub = host_internal_get_subsystems(viewport->host);

    uint32_t bg_color = (viewport->kind == HOST_VIEW_SCENE) ? HOST_COLOR_BG_SCENE : HOST_COLOR_BG_GAME;
    size_t total_px = (size_t)viewport->width * (size_t)viewport->height;
    for (size_t i = HOST_SZ_ZERO; i < total_px; i += HOST_SZ_ONE) { viewport->pixels[i] = bg_color; }

    int32_t cx = (int32_t)((float)viewport->width * HOST_HALF_FACTOR);
    int32_t cy = (int32_t)((float)viewport->height * HOST_HALF_FACTOR);
    int32_t ox = cx - (int32_t)(viewport->camera_x * viewport->camera_zoom);
    int32_t oy = cy + (int32_t)(viewport->camera_y * viewport->camera_zoom);
    if (viewport->kind == HOST_VIEW_SCENE) { draw_scene_grid(viewport, ox, oy); }

    if (world != NULL && sub != NULL) {
        size_t cap = world->entity_pool.capacity;
        for (size_t i = HOST_SZ_ZERO; i < cap; i += HOST_SZ_ONE) {
            if (world->entity_pool.alive_flags[i] == ECS_FLAG_ALIVE) {
                EntityId id = { .index = (uint32_t)i, .generation = world->entity_pool.generations[i] };
                const Transform3D *tf = (const Transform3D *)ecs_world_get(world, id, sub->transform_type);
                const Sprite2DComponent *sp = (const Sprite2DComponent *)ecs_world_get(world, id, sub->sprite_type);
                if (tf != NULL && (viewport->kind == HOST_VIEW_SCENE || (sp != NULL && sp->visible))) {
                    int32_t ex = (int32_t)((float)cx + (tf->position.x - viewport->camera_x) * viewport->camera_zoom);
                    int32_t ey = (int32_t)((float)cy - (tf->position.y - viewport->camera_y) * viewport->camera_zoom);
                    float sx = (tf->scale.x > HOST_F32_ZERO) ? tf->scale.x : HOST_F32_ONE;
                    float sy = (tf->scale.y > HOST_F32_ZERO) ? tf->scale.y : HOST_F32_ONE;
                    float base_hw = (float)HOST_ENTITY_BOX_HALF;
                    float base_hh = (float)HOST_ENTITY_BOX_HALF;
                    uint32_t col = HOST_COLOR_ENTITY_DEFAULT;
                    if (sp != NULL && sp->visible) {
                        if (sp->size.x > HOST_F32_ZERO) { base_hw = sp->size.x * HOST_HALF_FACTOR; }
                        if (sp->size.y > HOST_F32_ZERO) { base_hh = sp->size.y * HOST_HALF_FACTOR; }
                        uint32_t r = (uint32_t)(sp->color_tint.x * HOST_COLOR_BYTE_MAX);
                        uint32_t g = (uint32_t)(sp->color_tint.y * HOST_COLOR_BYTE_MAX);
                        uint32_t b = (uint32_t)(sp->color_tint.z * HOST_COLOR_BYTE_MAX);
                        col = HOST_COLOR_ALPHA_MASK | (r << HOST_SHIFT_RED) | (g << HOST_SHIFT_GREEN) | b;
                    }
                    int32_t hw = (int32_t)(base_hw * sx * viewport->camera_zoom);
                    int32_t hh = (int32_t)(base_hh * sy * viewport->camera_zoom);
                    if (hw < (int32_t)HOST_U32_ONE) { hw = (int32_t)HOST_U32_ONE; }
                    if (hh < (int32_t)HOST_U32_ONE) { hh = (int32_t)HOST_U32_ONE; }
                    draw_rect_fast(viewport->pixels, viewport->width, viewport->height, ex - hw, ey - hh, ex + hw, ey + hh, col);
                    engine_result_ignore(editor_gizmo_set_transform(&viewport->gizmo, tf->position, tf->rotation, tf->scale));
                }
            }
        }
    }

    out_frame->pixels = viewport->pixels;
    out_frame->width = viewport->width;
    out_frame->height = viewport->height;
    out_frame->stride_bytes = viewport->width * (uint32_t)sizeof(uint32_t);
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_pan(HostViewport *viewport, float delta_x, float delta_y)
{
    if (viewport == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    viewport->camera_x += delta_x;
    viewport->camera_y += delta_y;
    engine_result_ignore(editor_camera_pan(&viewport->editor_cam, delta_x, delta_y));
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_zoom(HostViewport *viewport, float zoom_factor)
{
    if (viewport == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    float new_zoom = viewport->camera_zoom * zoom_factor;
    if (new_zoom < HOST_ZOOM_MIN) { new_zoom = HOST_ZOOM_MIN; }
    if (new_zoom > HOST_ZOOM_MAX) { new_zoom = HOST_ZOOM_MAX; }
    viewport->camera_zoom = new_zoom;
    engine_result_ignore(editor_camera_controller_scroll(&viewport->cam_ctrl, zoom_factor - HOST_F32_ONE));
    return ENGINE_RESULT_OK;
}

EngineResult host_viewport_set_camera(HostViewport *viewport, float cam_x, float cam_y, float zoom)
{
    if (viewport == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    viewport->camera_x = cam_x;
    viewport->camera_y = cam_y;
    if (zoom >= HOST_ZOOM_MIN && zoom <= HOST_ZOOM_MAX) {
        viewport->camera_zoom = zoom;
    }
    return ENGINE_RESULT_OK;
}

uint32_t host_viewport_get_width(const HostViewport *viewport)
{
    return (viewport != NULL) ? viewport->width : HOST_U32_ZERO;
}

uint32_t host_viewport_get_height(const HostViewport *viewport)
{
    return (viewport != NULL) ? viewport->height : HOST_U32_ZERO;
}
