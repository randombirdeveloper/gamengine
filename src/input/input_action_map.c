#include "input/input_action_map.h"
#include <math.h>
#include <string.h>
#include "containers/dense_array.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct ActionEntry {
    StringId action_id;
    InputBinding bindings[INPUT_MAX_BINDINGS_PER_ACTION];
    size_t binding_count;
} ActionEntry;

struct InputActionMap {
    Allocator *allocator;
    StringInternTable name_pool;
    DenseArray actions;
    DenseArray axes_1d;
    DenseArray axes_2d;
    DenseArray axes_3d;
};

typedef bool (*BindingPredicate)(const InputDeviceState *state, const InputBinding *b);

static float evaluate_binding_value(const InputDeviceState *state, const InputBinding *b)
{
    if (state == NULL || b == NULL) { return INPUT_AXIS_ZERO; }
    if (b->type == INPUT_BINDING_KEY) {
        return input_device_is_key_down(state, (PlatformScancode)b->code) ? b->scale : INPUT_AXIS_ZERO;
    }
    if (b->type == INPUT_BINDING_MOUSE_BUTTON) {
        return input_device_is_mouse_down(state, (PlatformMouseButton)b->code) ? b->scale : INPUT_AXIS_ZERO;
    }
    if (b->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_down(state, b->device_slot, (PlatformGamepadButton)b->code)
                   ? b->scale
                   : INPUT_AXIS_ZERO;
    }
    if (b->type == INPUT_BINDING_GAMEPAD_AXIS) {
        return input_device_get_gamepad_axis(state, b->device_slot, (PlatformGamepadAxis)b->code) * b->scale;
    }
    return INPUT_AXIS_ZERO;
}

static bool eval_down(const InputDeviceState *s, const InputBinding *b)
{
    if (s == NULL || b == NULL) { return false; }
    if (b->type == INPUT_BINDING_KEY) { return input_device_is_key_down(s, (PlatformScancode)b->code); }
    if (b->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_down(s, (PlatformMouseButton)b->code); }
    if (b->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_down(s, b->device_slot, (PlatformGamepadButton)b->code);
    }
    if (b->type == INPUT_BINDING_GAMEPAD_AXIS) {
        return fabsf(input_device_get_gamepad_axis(s, b->device_slot, (PlatformGamepadAxis)b->code)) >
               INPUT_DEADZONE_RADIAL_DEFAULT;
    }
    return false;
}

static bool eval_pressed(const InputDeviceState *s, const InputBinding *b)
{
    if (s == NULL || b == NULL) { return false; }
    if (b->type == INPUT_BINDING_KEY) { return input_device_is_key_pressed(s, (PlatformScancode)b->code); }
    if (b->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_pressed(s, (PlatformMouseButton)b->code); }
    if (b->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_pressed(s, b->device_slot, (PlatformGamepadButton)b->code);
    }
    return false;
}

static bool eval_released(const InputDeviceState *s, const InputBinding *b)
{
    if (s == NULL || b == NULL) { return false; }
    if (b->type == INPUT_BINDING_KEY) { return input_device_is_key_released(s, (PlatformScancode)b->code); }
    if (b->type == INPUT_BINDING_MOUSE_BUTTON) { return input_device_is_mouse_released(s, (PlatformMouseButton)b->code); }
    if (b->type == INPUT_BINDING_GAMEPAD_BUTTON) {
        return input_device_is_gamepad_button_released(s, b->device_slot, (PlatformGamepadButton)b->code);
    }
    return false;
}

static bool check_action(const InputActionMap *map, const InputDeviceState *s, StringId id, BindingPredicate pred)
{
    if (map == NULL || s == NULL || id == U32_ZERO) { return false; }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&map->actions); idx += INDEX_STEP) {
        const ActionEntry *e = (const ActionEntry *)dense_array_get_const(&map->actions, idx);
        if (e->action_id == id) {
            for (size_t b = INDEX_FIRST; b < e->binding_count; b += INDEX_STEP) {
                if (pred(s, &e->bindings[b])) { return true; }
            }
            return false;
        }
    }
    return false;
}

EngineResult input_action_map_create(Allocator *allocator, InputActionMap **out_map)
{
    InputActionMap *map = NULL;
    StringInternConfig pool_cfg = {INPUT_MAX_ACTIONS, INPUT_STRING_POOL_BYTES};
    DenseArrayConfig act_cfg = {sizeof(ActionEntry), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_ACTIONS};
    DenseArrayConfig ax_cfg = {sizeof(Axis1DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    DenseArrayConfig ax2_cfg = {sizeof(Axis2DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    DenseArrayConfig ax3_cfg = {sizeof(Axis3DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    EngineResult status = (allocator != NULL && out_map != NULL)
                              ? allocator_alloc_zeroed(allocator, sizeof(InputActionMap), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&map)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    map->allocator = allocator;
    status = string_intern_create(allocator, &pool_cfg, &map->name_pool);
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &act_cfg, &map->actions); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &ax_cfg, &map->axes_1d); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &ax2_cfg, &map->axes_2d); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &ax3_cfg, &map->axes_3d); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(input_action_map_destroy(map));
        return status;
    }
    *out_map = map;
    return ENGINE_RESULT_OK;
}

Allocator *input_action_map_get_allocator(const InputActionMap *map)
{
    return (map != NULL) ? map->allocator : NULL;
}

EngineResult input_action_map_destroy(InputActionMap *map)
{
    if (map == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = map->allocator;
    engine_result_ignore(dense_array_destroy(&map->axes_3d));
    engine_result_ignore(dense_array_destroy(&map->axes_2d));
    engine_result_ignore(dense_array_destroy(&map->axes_1d));
    engine_result_ignore(dense_array_destroy(&map->actions));
    engine_result_ignore(string_intern_destroy(&map->name_pool));
    return allocator_free(allocator, map, sizeof(InputActionMap));
}

EngineResult input_action_map_bind_action(
    InputActionMap *map, StringView action_name, const InputBinding *binding, StringId *out_action_id)
{
    StringId id = U32_ZERO;
    ActionEntry *found = NULL;
    EngineResult status = (map != NULL && !string_view_is_empty(action_name) && binding != NULL)
                              ? string_intern_view(&map->name_pool, action_name, &id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&map->actions); idx += INDEX_STEP) {
        ActionEntry *e = (ActionEntry *)dense_array_get_mutable(&map->actions, idx);
        if (e->action_id == id) { found = e; break; }
    }
    if (found != NULL) {
        if (found->binding_count >= INPUT_MAX_BINDINGS_PER_ACTION) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        found->bindings[found->binding_count++] = *binding;
    } else {
        ActionEntry entry = {0};
        entry.action_id = id;
        entry.bindings[INDEX_FIRST] = *binding;
        entry.binding_count = SIZE_ONE;
        status = dense_array_push_back(&map->actions, &entry, NULL);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (out_action_id != NULL) { *out_action_id = id; }
    return ENGINE_RESULT_OK;
}

EngineResult input_action_map_bind_axis_1d(
    InputActionMap *map, StringView axis_name, const Axis1DDesc *desc, StringId *out_axis_id)
{
    StringId id = U32_ZERO;
    Axis1DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = id;
    status = dense_array_push_back(&map->axes_1d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = id; }
    return status;
}

EngineResult input_action_map_bind_axis_2d(
    InputActionMap *map, StringView axis_name, const Axis2DDesc *desc, StringId *out_axis_id)
{
    StringId id = U32_ZERO;
    Axis2DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = id;
    status = dense_array_push_back(&map->axes_2d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = id; }
    return status;
}

EngineResult input_action_map_bind_axis_3d(
    InputActionMap *map, StringView axis_name, const Axis3DDesc *desc, StringId *out_axis_id)
{
    StringId id = U32_ZERO;
    Axis3DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = id;
    status = dense_array_push_back(&map->axes_3d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = id; }
    return status;
}

bool input_action_map_is_action_down(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, eval_down);
}

bool input_action_map_is_action_pressed(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, eval_pressed);
}

bool input_action_map_is_action_released(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, eval_released);
}

float input_action_map_evaluate_axis_1d(const InputActionMap *map, const InputDeviceState *state, StringId axis_id)
{
    if (map == NULL || state == NULL || axis_id == U32_ZERO) { return INPUT_AXIS_ZERO; }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&map->axes_1d); idx += INDEX_STEP) {
        const Axis1DDesc *d = (const Axis1DDesc *)dense_array_get_const(&map->axes_1d, idx);
        if (d->axis_id == axis_id) {
            float val = evaluate_binding_value(state, &d->pos_binding) - evaluate_binding_value(state, &d->neg_binding);
            return (val < INPUT_AXIS_MIN) ? INPUT_AXIS_MIN : ((val > INPUT_AXIS_MAX) ? INPUT_AXIS_MAX : val);
        }
    }
    return INPUT_AXIS_ZERO;
}

void input_action_map_evaluate_axis_2d(
    const InputActionMap *map, const InputDeviceState *state, StringId axis_id, float *out_x, float *out_y)
{
    if (out_x != NULL) { *out_x = INPUT_AXIS_ZERO; }
    if (out_y != NULL) { *out_y = INPUT_AXIS_ZERO; }
    if (map == NULL || state == NULL || axis_id == U32_ZERO || out_x == NULL || out_y == NULL) { return; }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&map->axes_2d); idx += INDEX_STEP) {
        const Axis2DDesc *d = (const Axis2DDesc *)dense_array_get_const(&map->axes_2d, idx);
        if (d->axis_id == axis_id) {
            float rx = evaluate_binding_value(state, &d->pos_x) - evaluate_binding_value(state, &d->neg_x);
            float ry = evaluate_binding_value(state, &d->pos_y) - evaluate_binding_value(state, &d->neg_y);
            float len = sqrtf(rx * rx + ry * ry);
            if (len > INPUT_AXIS_MAX) { rx /= len; ry /= len; }
            *out_x = rx;
            *out_y = ry;
            return;
        }
    }
}

void input_action_map_evaluate_axis_3d(
    const InputActionMap *map,
    const InputDeviceState *state,
    StringId axis_id,
    float *out_x,
    float *out_y,
    float *out_z)
{
    if (out_x != NULL) { *out_x = INPUT_AXIS_ZERO; }
    if (out_y != NULL) { *out_y = INPUT_AXIS_ZERO; }
    if (out_z != NULL) { *out_z = INPUT_AXIS_ZERO; }
    if (map == NULL || state == NULL || axis_id == U32_ZERO || out_x == NULL || out_y == NULL || out_z == NULL) {
        return;
    }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&map->axes_3d); idx += INDEX_STEP) {
        const Axis3DDesc *d = (const Axis3DDesc *)dense_array_get_const(&map->axes_3d, idx);
        if (d->axis_id == axis_id) {
            float rx = evaluate_binding_value(state, &d->pos_x) - evaluate_binding_value(state, &d->neg_x);
            float ry = evaluate_binding_value(state, &d->pos_y) - evaluate_binding_value(state, &d->neg_y);
            float rz = evaluate_binding_value(state, &d->pos_z) - evaluate_binding_value(state, &d->neg_z);
            float len = sqrtf(rx * rx + ry * ry + rz * rz);
            if (len > INPUT_AXIS_MAX) { rx /= len; ry /= len; rz /= len; }
            *out_x = rx;
            *out_y = ry;
            *out_z = rz;
            return;
        }
    }
}
