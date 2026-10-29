#ifndef BLUEPRINT_NODE_H
#define BLUEPRINT_NODE_H

#include "blueprint/blueprint_defs.h"

typedef struct BlueprintPin
{
    char name[BLUEPRINT_NAME_MAX_BYTES];
    BlueprintPinType type;
    BlueprintPinDir dir;
    BlueprintValue default_value;
} BlueprintPin;

typedef struct BlueprintNode
{
    uint32_t id;
    BlueprintNodeKind kind;
    uint32_t sub_type;
    char name[BLUEPRINT_NAME_MAX_BYTES];
    uint32_t pin_count;
    BlueprintPin pins[BLUEPRINT_MAX_PINS_PER_NODE];
    float pos_x;
    float pos_y;
} BlueprintNode;

EngineResult blueprint_node_init(
    BlueprintNode *node,
    uint32_t id,
    BlueprintNodeKind kind,
    uint32_t sub_type,
    const char *name,
    float pos_x,
    float pos_y);

EngineResult blueprint_node_add_pin(
    BlueprintNode *node,
    const char *name,
    BlueprintPinType type,
    BlueprintPinDir dir,
    BlueprintValue default_val,
    uint32_t *out_pin_idx);

EngineResult blueprint_node_find_pin(
    const BlueprintNode *node,
    const char *name,
    BlueprintPinDir dir,
    uint32_t *out_pin_idx);

EngineResult blueprint_node_set_pin_default(
    BlueprintNode *node,
    uint32_t pin_idx,
    BlueprintValue val);

EngineResult blueprint_node_get_pin(
    const BlueprintNode *node,
    uint32_t pin_idx,
    const BlueprintPin **out_pin);

#endif
