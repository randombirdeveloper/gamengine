#include "blueprint/blueprint_serializer.h"
#include <string.h>
#include "core/core_defs.h"

ENGINE_NODISCARD EngineResult blueprint_serializer_save(
    const BlueprintGraph *graph,
    Allocator *allocator,
    uint8_t **out_bytes,
    size_t *out_size)
{
    if (graph == NULL || allocator == NULL || out_bytes == NULL || out_size == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t nodes_size = (size_t)graph->node_count * sizeof(BlueprintNode);
    size_t conns_size = (size_t)graph->connection_count * sizeof(BlueprintConnection);
    size_t vars_size = (size_t)graph->variable_count * sizeof(BlueprintVariable);
    size_t total_size = sizeof(BlueprintDiskHeader) + nodes_size + conns_size + vars_size;

    uint8_t *buf = NULL;
    EngineResult res = allocator_alloc(allocator, total_size, _Alignof(BlueprintDiskHeader), (void **)&buf);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    BlueprintDiskHeader *hdr = (BlueprintDiskHeader *)buf;
    memcpy(hdr->magic, BLUEPRINT_SERIALIZER_MAGIC, BLUEPRINT_SERIALIZER_MAGIC_LEN);
    hdr->version = BLUEPRINT_SERIALIZER_FORMAT_VERSION;
    hdr->node_count = graph->node_count;
    hdr->connection_count = graph->connection_count;
    hdr->variable_count = graph->variable_count;
    hdr->next_node_id = graph->next_node_id;

    size_t offset = sizeof(BlueprintDiskHeader);

    if (nodes_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(buf + offset, graph->nodes, nodes_size);
        offset += nodes_size;
    }

    if (conns_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(buf + offset, graph->connections, conns_size);
        offset += conns_size;
    }

    if (vars_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(buf + offset, graph->variables, vars_size);
    }

    *out_bytes = buf;
    *out_size = total_size;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult blueprint_serializer_load(
    BlueprintGraph *out_graph,
    Allocator *allocator,
    const uint8_t *bytes,
    size_t size)
{
    if (out_graph == NULL || allocator == NULL || bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (size < sizeof(BlueprintDiskHeader)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    const BlueprintDiskHeader *hdr = (const BlueprintDiskHeader *)bytes;
    if (memcmp(hdr->magic, BLUEPRINT_SERIALIZER_MAGIC, BLUEPRINT_SERIALIZER_MAGIC_LEN) != (int)BLUEPRINT_U32_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->version != BLUEPRINT_SERIALIZER_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->node_count > BLUEPRINT_MAX_NODES ||
        hdr->connection_count > BLUEPRINT_MAX_CONNECTIONS ||
        hdr->variable_count > BLUEPRINT_MAX_VARIABLES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    size_t nodes_size = (size_t)hdr->node_count * sizeof(BlueprintNode);
    size_t conns_size = (size_t)hdr->connection_count * sizeof(BlueprintConnection);
    size_t vars_size = (size_t)hdr->variable_count * sizeof(BlueprintVariable);
    size_t expected_size = sizeof(BlueprintDiskHeader) + nodes_size + conns_size + vars_size;

    if (size < expected_size) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    EngineResult res = blueprint_graph_init(out_graph, allocator);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    out_graph->node_count = hdr->node_count;
    out_graph->connection_count = hdr->connection_count;
    out_graph->variable_count = hdr->variable_count;
    out_graph->next_node_id = hdr->next_node_id;

    size_t offset = sizeof(BlueprintDiskHeader);

    if (nodes_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(out_graph->nodes, bytes + offset, nodes_size);
        offset += nodes_size;
    }

    if (conns_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(out_graph->connections, bytes + offset, conns_size);
        offset += conns_size;
    }

    if (vars_size > BLUEPRINT_SIZE_ZERO) {
        memcpy(out_graph->variables, bytes + offset, vars_size);
    }

    return ENGINE_RESULT_OK;
}
