#ifndef BLUEPRINT_GRAPH_H
#define BLUEPRINT_GRAPH_H

#include "blueprint/blueprint_node.h"
#include "memory/allocator.h"

typedef struct BlueprintConnection
{
    uint32_t from_node_id;
    uint32_t from_pin_idx;
    uint32_t to_node_id;
    uint32_t to_pin_idx;
} BlueprintConnection;

typedef struct BlueprintVariable
{
    char name[BLUEPRINT_NAME_MAX_BYTES];
    BlueprintPinType type;
    BlueprintValue initial_value;
} BlueprintVariable;

typedef struct BlueprintGraph
{
    Allocator *allocator;
    uint32_t node_count;
    BlueprintNode nodes[BLUEPRINT_MAX_NODES];
    uint32_t connection_count;
    BlueprintConnection connections[BLUEPRINT_MAX_CONNECTIONS];
    uint32_t variable_count;
    BlueprintVariable variables[BLUEPRINT_MAX_VARIABLES];
    uint32_t next_node_id;
} BlueprintGraph;

EngineResult blueprint_graph_init(
    BlueprintGraph *graph,
    Allocator *allocator);

EngineResult blueprint_graph_cleanup(
    BlueprintGraph *graph);

EngineResult blueprint_graph_add_node(
    BlueprintGraph *graph,
    BlueprintNodeKind kind,
    uint32_t sub_type,
    const char *name,
    float pos_x,
    float pos_y,
    uint32_t *out_node_id);

EngineResult blueprint_graph_remove_node(
    BlueprintGraph *graph,
    uint32_t node_id);

EngineResult blueprint_graph_find_node(
    BlueprintGraph *graph,
    uint32_t node_id,
    BlueprintNode **out_node);

EngineResult blueprint_graph_get_node_const(
    const BlueprintGraph *graph,
    uint32_t node_id,
    const BlueprintNode **out_node);

EngineResult blueprint_graph_connect(
    BlueprintGraph *graph,
    uint32_t from_node_id,
    uint32_t from_pin_idx,
    uint32_t to_node_id,
    uint32_t to_pin_idx);

EngineResult blueprint_graph_disconnect(
    BlueprintGraph *graph,
    uint32_t connection_idx);

EngineResult blueprint_graph_add_variable(
    BlueprintGraph *graph,
    const char *name,
    BlueprintPinType type,
    BlueprintValue initial_val,
    uint32_t *out_var_idx);

EngineResult blueprint_graph_find_variable(
    const BlueprintGraph *graph,
    const char *name,
    uint32_t *out_var_idx);

EngineResult blueprint_graph_validate(
    const BlueprintGraph *graph);

#endif
