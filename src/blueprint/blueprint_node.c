#include "blueprint/blueprint_node.h"
#include <string.h>

static void blueprint_copy_string(
    char *dest,
    size_t dest_size,
    const char *src)
{
    size_t idx = BLUEPRINT_SIZE_ZERO;
    if (dest == NULL || dest_size == BLUEPRINT_SIZE_ZERO) {
        return;
    }
    if (src == NULL) {
        dest[BLUEPRINT_SIZE_ZERO] = (char)BLUEPRINT_U32_ZERO;
        return;
    }
    while (idx + BLUEPRINT_SIZE_ONE < dest_size && src[idx] != (char)BLUEPRINT_U32_ZERO) {
        dest[idx] = src[idx];
        idx += BLUEPRINT_SIZE_ONE;
    }
    dest[idx] = (char)BLUEPRINT_U32_ZERO;
}

static bool blueprint_strings_equal(const char *a, const char *b)
{
    size_t i = BLUEPRINT_SIZE_ZERO;
    if (a == NULL || b == NULL) {
        return false;
    }
    while (a[i] != (char)BLUEPRINT_U32_ZERO && b[i] != (char)BLUEPRINT_U32_ZERO) {
        if (a[i] != b[i]) {
            return false;
        }
        i += BLUEPRINT_SIZE_ONE;
    }
    return a[i] == b[i];
}

EngineResult blueprint_node_init(
    BlueprintNode *node,
    uint32_t id,
    BlueprintNodeKind kind,
    uint32_t sub_type,
    const char *name,
    float pos_x,
    float pos_y)
{
    if (node == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(node, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintNode));
    node->id = id;
    node->kind = kind;
    node->sub_type = sub_type;
    blueprint_copy_string(node->name, BLUEPRINT_NAME_MAX_BYTES, name);
    node->pin_count = BLUEPRINT_U32_ZERO;
    node->pos_x = pos_x;
    node->pos_y = pos_y;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_node_add_pin(
    BlueprintNode *node,
    const char *name,
    BlueprintPinType type,
    BlueprintPinDir dir,
    BlueprintValue default_val,
    uint32_t *out_pin_idx)
{
    if (node == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (node->pin_count >= BLUEPRINT_MAX_PINS_PER_NODE) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = node->pin_count;
    BlueprintPin *pin = &node->pins[idx];
    blueprint_copy_string(pin->name, BLUEPRINT_NAME_MAX_BYTES, name);
    pin->type = type;
    pin->dir = dir;
    pin->default_value = default_val;
    node->pin_count += BLUEPRINT_U32_ONE;
    if (out_pin_idx != NULL) {
        *out_pin_idx = idx;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_node_find_pin(
    const BlueprintNode *node,
    const char *name,
    BlueprintPinDir dir,
    uint32_t *out_pin_idx)
{
    if (node == NULL || name == NULL || out_pin_idx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < node->pin_count; ++i) {
        if (node->pins[i].dir == dir && blueprint_strings_equal(node->pins[i].name, name)) {
            *out_pin_idx = i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult blueprint_node_set_pin_default(
    BlueprintNode *node,
    uint32_t pin_idx,
    BlueprintValue val)
{
    if (node == NULL || pin_idx >= node->pin_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    node->pins[pin_idx].default_value = val;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_node_get_pin(
    const BlueprintNode *node,
    uint32_t pin_idx,
    const BlueprintPin **out_pin)
{
    if (node == NULL || pin_idx >= node->pin_count || out_pin == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pin = &node->pins[pin_idx];
    return ENGINE_RESULT_OK;
}
