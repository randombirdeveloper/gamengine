#include "blueprint/blueprint_graph.h"
#include <string.h>

static void graph_copy_string(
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

static bool graph_strings_equal(const char *a, const char *b)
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

EngineResult blueprint_graph_init(
    BlueprintGraph *graph,
    Allocator *allocator)
{
    if (graph == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(graph, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintGraph));
    graph->allocator = allocator;
    graph->node_count = BLUEPRINT_U32_ZERO;
    graph->connection_count = BLUEPRINT_U32_ZERO;
    graph->variable_count = BLUEPRINT_U32_ZERO;
    graph->next_node_id = BLUEPRINT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_cleanup(
    BlueprintGraph *graph)
{
    if (graph == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(graph, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintGraph));
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_add_node(
    BlueprintGraph *graph,
    BlueprintNodeKind kind,
    uint32_t sub_type,
    const char *name,
    float pos_x,
    float pos_y,
    uint32_t *out_node_id)
{
    if (graph == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (graph->node_count >= BLUEPRINT_MAX_NODES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t node_id = graph->next_node_id;
    graph->next_node_id += BLUEPRINT_U32_ONE;
    uint32_t idx = graph->node_count;
    EngineResult res = blueprint_node_init(&graph->nodes[idx], node_id, kind, sub_type, name, pos_x, pos_y);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    graph->node_count += BLUEPRINT_U32_ONE;
    if (out_node_id != NULL) {
        *out_node_id = node_id;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_find_node(
    BlueprintGraph *graph,
    uint32_t node_id,
    BlueprintNode **out_node)
{
    if (graph == NULL || out_node == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->node_count; ++i) {
        if (graph->nodes[i].id == node_id) {
            *out_node = &graph->nodes[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult blueprint_graph_get_node_const(
    const BlueprintGraph *graph,
    uint32_t node_id,
    const BlueprintNode **out_node)
{
    if (graph == NULL || out_node == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->node_count; ++i) {
        if (graph->nodes[i].id == node_id) {
            *out_node = &graph->nodes[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult blueprint_graph_remove_node(
    BlueprintGraph *graph,
    uint32_t node_id)
{
    if (graph == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t found_idx = BLUEPRINT_U32_INVALID;
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->node_count; ++i) {
        if (graph->nodes[i].id == node_id) {
            found_idx = i;
            break;
        }
    }
    if (found_idx == BLUEPRINT_U32_INVALID) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    uint32_t conn_idx = BLUEPRINT_U32_ZERO;
    while (conn_idx < graph->connection_count) {
        BlueprintConnection *c = &graph->connections[conn_idx];
        if (c->from_node_id == node_id || c->to_node_id == node_id) {
            blueprint_graph_disconnect(graph, conn_idx);
        } else {
            conn_idx += BLUEPRINT_U32_ONE;
        }
    }
    if (found_idx + BLUEPRINT_U32_ONE < graph->node_count) {
        graph->nodes[found_idx] = graph->nodes[graph->node_count - BLUEPRINT_U32_ONE];
    }
    graph->node_count -= BLUEPRINT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_connect(
    BlueprintGraph *graph,
    uint32_t from_node_id,
    uint32_t from_pin_idx,
    uint32_t to_node_id,
    uint32_t to_pin_idx)
{
    if (graph == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (graph->connection_count >= BLUEPRINT_MAX_CONNECTIONS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    const BlueprintNode *from_node = NULL;
    const BlueprintNode *to_node = NULL;
    if (blueprint_graph_get_node_const(graph, from_node_id, &from_node) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (blueprint_graph_get_node_const(graph, to_node_id, &to_node) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (from_pin_idx >= from_node->pin_count || to_pin_idx >= to_node->pin_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const BlueprintPin *p_from = &from_node->pins[from_pin_idx];
    const BlueprintPin *p_to = &to_node->pins[to_pin_idx];
    if (p_from->dir != BLUEPRINT_PIN_DIR_OUTPUT || p_to->dir != BLUEPRINT_PIN_DIR_INPUT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (p_from->type != p_to->type) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->connection_count; ++i) {
        const BlueprintConnection *c = &graph->connections[i];
        if (c->from_node_id == from_node_id && c->from_pin_idx == from_pin_idx &&
            c->to_node_id == to_node_id && c->to_pin_idx == to_pin_idx) {
            return ENGINE_RESULT_OK;
        }
    }
    uint32_t idx = graph->connection_count;
    graph->connections[idx].from_node_id = from_node_id;
    graph->connections[idx].from_pin_idx = from_pin_idx;
    graph->connections[idx].to_node_id = to_node_id;
    graph->connections[idx].to_pin_idx = to_pin_idx;
    graph->connection_count += BLUEPRINT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_disconnect(
    BlueprintGraph *graph,
    uint32_t connection_idx)
{
    if (graph == NULL || connection_idx >= graph->connection_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (connection_idx + BLUEPRINT_U32_ONE < graph->connection_count) {
        graph->connections[connection_idx] = graph->connections[graph->connection_count - BLUEPRINT_U32_ONE];
    }
    graph->connection_count -= BLUEPRINT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_add_variable(
    BlueprintGraph *graph,
    const char *name,
    BlueprintPinType type,
    BlueprintValue initial_val,
    uint32_t *out_var_idx)
{
    if (graph == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (graph->variable_count >= BLUEPRINT_MAX_VARIABLES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = graph->variable_count;
    graph_copy_string(graph->variables[idx].name, BLUEPRINT_NAME_MAX_BYTES, name);
    graph->variables[idx].type = type;
    graph->variables[idx].initial_value = initial_val;
    graph->variable_count += BLUEPRINT_U32_ONE;
    if (out_var_idx != NULL) {
        *out_var_idx = idx;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_graph_find_variable(
    const BlueprintGraph *graph,
    const char *name,
    uint32_t *out_var_idx)
{
    if (graph == NULL || name == NULL || out_var_idx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->variable_count; ++i) {
        if (graph_strings_equal(graph->variables[i].name, name)) {
            *out_var_idx = i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult blueprint_graph_validate(
    const BlueprintGraph *graph)
{
    if (graph == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->connection_count; ++i) {
        const BlueprintConnection *c = &graph->connections[i];
        const BlueprintNode *from_node = NULL;
        const BlueprintNode *to_node = NULL;
        if (blueprint_graph_get_node_const(graph, c->from_node_id, &from_node) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_NOT_FOUND;
        }
        if (blueprint_graph_get_node_const(graph, c->to_node_id, &to_node) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_NOT_FOUND;
        }
        if (c->from_pin_idx >= from_node->pin_count || c->to_pin_idx >= to_node->pin_count) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (from_node->pins[c->from_pin_idx].type != to_node->pins[c->to_pin_idx].type) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    return ENGINE_RESULT_OK;
}
