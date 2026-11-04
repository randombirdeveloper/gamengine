#include "game/fps_view_buffers.h"
#include "game/fps_view_types.h"
#include "game/fps_view_mesh.h"

void fps_view_set_hud_texts(FpsView *view, const FpsHudTexts *texts)
{
    if (view != NULL) { view->hud_texts = texts; }
}

EngineResult fps_view_resize(FpsView *view, uint32_t width, uint32_t height)
{
    if (view == NULL || width == U32_ZERO || height == U32_ZERO || width > INT32_MAX || height > INT32_MAX ||
        (size_t)width > SIZE_MAX / sizeof(uint32_t) / height) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (view->width == width && view->height == height) { return ENGINE_RESULT_OK; }
    size_t bytes = (size_t)width * height * sizeof(uint32_t);
    uint32_t *pixels = NULL;
    float *depth = NULL;
    EngineResult status = allocator_alloc_zeroed(view->allocator, bytes, _Alignof(uint32_t), (void **)&pixels);
    if (status == ENGINE_RESULT_OK) {
        status = allocator_alloc_zeroed(view->allocator, bytes, _Alignof(float), (void **)&depth);
    }
    if (status != ENGINE_RESULT_OK) {
        if (pixels != NULL) { engine_result_ignore(allocator_free(view->allocator, pixels, bytes)); }
        return status;
    }
    size_t old_bytes = (size_t)view->width * view->height * sizeof(uint32_t);
    if (view->pixels != NULL) { engine_result_ignore(allocator_free(view->allocator, view->pixels, old_bytes)); }
    if (view->depth_buffer != NULL) { engine_result_ignore(allocator_free(view->allocator, view->depth_buffer, old_bytes)); }
    view->pixels = pixels;
    view->depth_buffer = depth;
    view->width = width;
    view->height = height;
    return ENGINE_RESULT_OK;
}

EngineResult fps_view_create(Allocator *allocator, uint32_t width, uint32_t height, FpsView **out_view)
{
    if (out_view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_view = NULL;
    if (allocator == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsView *view = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(*view), _Alignof(FpsView), (void **)&view);
    if (status != ENGINE_RESULT_OK) { return status; }
    view->allocator = allocator;
    status = fps_view_resize(view, width, height);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_view_destroy(view));
        return status;
    }
    *out_view = view;
    return ENGINE_RESULT_OK;
}

EngineResult fps_view_destroy(FpsView *view)
{
    if (view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = view->allocator;
    size_t bytes = (size_t)view->width * view->height * sizeof(uint32_t);
    if (view->pixels != NULL) { engine_result_ignore(allocator_free(allocator, view->pixels, bytes)); }
    if (view->depth_buffer != NULL) { engine_result_ignore(allocator_free(allocator, view->depth_buffer, bytes)); }
    fps_view_mesh_free(allocator, view->zombie_mesh);
    fps_view_mesh_free(allocator, view->ak47_mesh);
    fps_view_mesh_free(allocator, view->door_mesh);
    fps_view_mesh_free(allocator, view->char_mesh);
    fps_view_mesh_free(allocator, view->target_mesh);
    return allocator_free(allocator, view, sizeof(*view));
}

const uint32_t *fps_view_get_pixel_buffer(const FpsView *view) { return view != NULL ? view->pixels : NULL; }
uint32_t *fps_view_get_pixels_mut(FpsView *view) { return view != NULL ? view->pixels : NULL; }
uint32_t fps_view_get_width(const FpsView *view) { return view != NULL ? view->width : U32_ZERO; }
uint32_t fps_view_get_height(const FpsView *view) { return view != NULL ? view->height : U32_ZERO; }
