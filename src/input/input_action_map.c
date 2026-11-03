#include "input/input_action_map.h"
#include "input/input_binding_state.h"
#include <math.h>
#include <string.h>
#include "containers/dense_array.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct InputActionMap {
    Allocator *allocator;
    StringInternTable name_pool;
    DenseArray actions;
    DenseArray axes_1d;
    DenseArray axes_2d;
    DenseArray axes_3d;
};

typedef bool (*BindingPredicate)(const InputDeviceState *state, const InputBinding *binding_index);

static bool check_action(const InputActionMap *map, const InputDeviceState *state, StringId name_id, BindingPredicate predicate)
{
    if (map == NULL || state == NULL || name_id == U32_ZERO) { return false; }
    for (size_t entry_index = INDEX_FIRST; entry_index < dense_array_count(&map->actions); entry_index += INDEX_STEP) {
        const InputActionDesc *entry = (const InputActionDesc *)dense_array_get_const(&map->actions, entry_index);
        if (entry->action_id == name_id) {
            for (size_t binding_index = INDEX_FIRST; binding_index < entry->binding_count; binding_index += INDEX_STEP) {
                if (predicate(state, &entry->bindings[binding_index])) { return true; }
            }
            return false;
        }
    }
    return false;
}

EngineResult input_action_map_create(Allocator *allocator, InputActionMap **out_map)
{
    InputActionMap *map = NULL;
    StringInternConfig pool_config = {INPUT_MAX_ACTIONS, INPUT_STRING_POOL_BYTES};
    DenseArrayConfig action_config = {sizeof(InputActionDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_ACTIONS};
    DenseArrayConfig axis1d_config = {sizeof(Axis1DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    DenseArrayConfig axis2d_config = {sizeof(Axis2DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    DenseArrayConfig axis3d_config = {sizeof(Axis3DDesc), MEMORY_PTR_ALIGNMENT_BYTES, INPUT_MAX_AXES};
    EngineResult status = (allocator != NULL && out_map != NULL)
                              ? allocator_alloc_zeroed(allocator, sizeof(InputActionMap), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&map)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    map->allocator = allocator;
    status = string_intern_create(allocator, &pool_config, &map->name_pool);
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &action_config, &map->actions); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &axis1d_config, &map->axes_1d); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &axis2d_config, &map->axes_2d); }
    if (status == ENGINE_RESULT_OK) { status = dense_array_create(allocator, &axis3d_config, &map->axes_3d); }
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
    StringId name_id = U32_ZERO;
    InputActionDesc *found = NULL;
    EngineResult status = (map != NULL && !string_view_is_empty(action_name) && input_binding_state_valid(binding))
                              ? string_intern_view(&map->name_pool, action_name, &name_id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t entry_index = INDEX_FIRST; entry_index < dense_array_count(&map->actions); entry_index += INDEX_STEP) {
        InputActionDesc *entry = (InputActionDesc *)dense_array_get_mutable(&map->actions, entry_index);
        if (entry->action_id == name_id) { found = entry; break; }
    }
    if (found != NULL) {
        if (found->binding_count >= INPUT_MAX_BINDINGS_PER_ACTION) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        found->bindings[found->binding_count++] = *binding;
    } else {
        InputActionDesc entry = {0};
        entry.action_id = name_id;
        entry.bindings[INDEX_FIRST] = *binding;
        entry.binding_count = SIZE_ONE;
        status = dense_array_push_back(&map->actions, &entry, NULL);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (out_action_id != NULL) { *out_action_id = name_id; }
    return ENGINE_RESULT_OK;
}

EngineResult input_action_map_bind_axis_1d(
    InputActionMap *map, StringView axis_name, const Axis1DDesc *desc, StringId *out_axis_id)
{
    StringId name_id = U32_ZERO;
    Axis1DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &name_id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = name_id;
    status = dense_array_push_back(&map->axes_1d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = name_id; }
    return status;
}

EngineResult input_action_map_bind_axis_2d(
    InputActionMap *map, StringView axis_name, const Axis2DDesc *desc, StringId *out_axis_id)
{
    StringId name_id = U32_ZERO;
    Axis2DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &name_id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = name_id;
    status = dense_array_push_back(&map->axes_2d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = name_id; }
    return status;
}

EngineResult input_action_map_bind_axis_3d(
    InputActionMap *map, StringView axis_name, const Axis3DDesc *desc, StringId *out_axis_id)
{
    StringId name_id = U32_ZERO;
    Axis3DDesc entry = {0};
    EngineResult status = (map != NULL && desc != NULL && !string_view_is_empty(axis_name))
                              ? string_intern_view(&map->name_pool, axis_name, &name_id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) { return status; }
    entry = *desc;
    entry.axis_id = name_id;
    status = dense_array_push_back(&map->axes_3d, &entry, NULL);
    if (status == ENGINE_RESULT_OK && out_axis_id != NULL) { *out_axis_id = name_id; }
    return status;
}

bool input_action_map_is_action_down(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, input_binding_state_down);
}

bool input_action_map_is_action_pressed(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, input_binding_state_pressed);
}

bool input_action_map_is_action_released(const InputActionMap *map, const InputDeviceState *state, StringId action_id)
{
    return check_action(map, state, action_id, input_binding_state_released);
}

float input_action_map_evaluate_axis_1d(const InputActionMap *map, const InputDeviceState *state, StringId axis_id)
{
    if (map == NULL || state == NULL || axis_id == U32_ZERO) { return INPUT_AXIS_ZERO; }
    for (size_t entry_index = INDEX_FIRST; entry_index < dense_array_count(&map->axes_1d); entry_index += INDEX_STEP) {
        const Axis1DDesc *axis = (const Axis1DDesc *)dense_array_get_const(&map->axes_1d, entry_index);
        if (axis->axis_id == axis_id) {
            float value = input_binding_state_value(state, &axis->pos_binding) - input_binding_state_value(state, &axis->neg_binding);
            return (value < INPUT_AXIS_MIN) ? INPUT_AXIS_MIN : ((value > INPUT_AXIS_MAX) ? INPUT_AXIS_MAX : value);
        }
    }
    return INPUT_AXIS_ZERO;
}

void input_action_map_evaluate_axis_2d(const InputActionMap *map, const InputDeviceState *state, StringId axis_id, Vec3 *out_value)
{
    if (out_value == NULL) { return; }
    *out_value = (Vec3)CORE_ZERO_INIT;
    if (map == NULL || state == NULL || axis_id == U32_ZERO) { return; }
    for (size_t index = INDEX_FIRST; index < dense_array_count(&map->axes_2d); index += INDEX_STEP) {
        const Axis2DDesc *axis = dense_array_get_const(&map->axes_2d, index);
        if (axis->axis_id != axis_id) { continue; }
        Axis3DDesc adapted = {.pos_x = axis->pos_x, .neg_x = axis->neg_x, .pos_y = axis->pos_y, .neg_y = axis->neg_y};
        *out_value = input_binding_state_axis(state, &adapted);
        return;
    }
}

void input_action_map_evaluate_axis_3d(const InputActionMap *map, const InputDeviceState *state, StringId axis_id, Vec3 *out_value)
{
    if (out_value == NULL) { return; }
    *out_value = (Vec3)CORE_ZERO_INIT;
    if (map == NULL || state == NULL || axis_id == U32_ZERO) { return; }
    for (size_t index = INDEX_FIRST; index < dense_array_count(&map->axes_3d); index += INDEX_STEP) {
        const Axis3DDesc *axis = dense_array_get_const(&map->axes_3d, index);
        if (axis->axis_id != axis_id) { continue; }
        *out_value = input_binding_state_axis(state, axis);
        return;
    }
}

EngineResult input_action_map_find_action(const InputActionMap *map, StringView name, InputActionDesc *out_action)
{
    if (map == NULL || out_action == NULL || string_view_is_empty(name)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (size_t index = INDEX_FIRST; index < dense_array_count(&map->actions); index += INDEX_STEP) {
        const InputActionDesc *entry = dense_array_get_const(&map->actions, index);
        StringView entry_name = {0};
        EngineResult status = string_intern_resolve_view(&map->name_pool, entry->action_id, &entry_name);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (string_view_equals(entry_name, name)) { *out_action = *entry; return ENGINE_RESULT_OK; }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult input_action_map_rebind_action(InputActionMap *map, StringView name, const InputBinding *binding)
{
    if (!input_binding_state_valid(binding)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    InputActionDesc action = {0};
    EngineResult status = input_action_map_find_action(map, name, &action);
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t index = INDEX_FIRST; index < dense_array_count(&map->actions); index += INDEX_STEP) {
        InputActionDesc *entry = dense_array_get_mutable(&map->actions, index);
        if (entry->action_id == action.action_id) {
            entry->bindings[INDEX_FIRST] = *binding;
            entry->binding_count = SIZE_ONE;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
