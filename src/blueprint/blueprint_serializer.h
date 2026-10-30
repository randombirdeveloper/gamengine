#ifndef BLUEPRINT_SERIALIZER_H
#define BLUEPRINT_SERIALIZER_H

#include "blueprint/blueprint_graph.h"
#include "blueprint/blueprint_serializer_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult blueprint_serializer_save(
    const BlueprintGraph *graph,
    Allocator *allocator,
    uint8_t **out_bytes,
    size_t *out_size);

ENGINE_NODISCARD EngineResult blueprint_serializer_load(
    BlueprintGraph *out_graph,
    Allocator *allocator,
    const uint8_t *bytes,
    size_t size);

#endif
