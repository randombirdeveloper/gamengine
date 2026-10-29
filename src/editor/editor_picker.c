#include "editor/editor_picker.h"
#include <string.h>

EngineResult editor_picker_init(
    EditorPicker *picker)
{
    if (picker == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(picker, (int)EDITOR_U32_ZERO, sizeof(EditorPicker));
    picker->item_count = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_picker_clear(
    EditorPicker *picker)
{
    if (picker == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    picker->item_count = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_picker_register_entity(
    EditorPicker *picker,
    Handle entity,
    AABB3 bounds)
{
    if (picker == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (picker->item_count >= EDITOR_PICKER_MAX_ITEMS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    EditorPickerItem *item = &picker->items[picker->item_count];
    item->entity = entity;
    item->bounds = bounds;
    picker->item_count += EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_picker_raycast(
    const EditorPicker *picker,
    Ray3 ray,
    EditorPickerHit *out_hit)
{
    if (picker == NULL || out_hit == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float closest_dist = RAY3_T_MAX_INIT;
    bool found_hit = false;
    Handle hit_entity;
    memset(&hit_entity, (int)EDITOR_U32_ZERO, sizeof(Handle));

    for (uint32_t idx = EDITOR_U32_ZERO; idx < picker->item_count; idx += EDITOR_U32_ONE) {
        const EditorPickerItem *item = &picker->items[idx];
        float t_min = EDITOR_F32_ZERO;
        float t_max = EDITOR_F32_ZERO;
        if (ray3_intersect_aabb(ray, item->bounds, &t_min, &t_max)) {
            float hit_dist = t_min;
            if (hit_dist < EDITOR_F32_ZERO) {
                hit_dist = t_max;
            }
            if (hit_dist >= EDITOR_F32_ZERO && hit_dist < closest_dist) {
                closest_dist = hit_dist;
                hit_entity = item->entity;
                found_hit = true;
            }
        }
    }

    if (!found_hit) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    out_hit->entity = hit_entity;
    out_hit->distance = closest_dist;
    out_hit->point = ray3_at(ray, closest_dist);
    return ENGINE_RESULT_OK;
}
