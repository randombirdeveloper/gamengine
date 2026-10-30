#ifndef BLUEPRINT_SERIALIZER_DEFS_H
#define BLUEPRINT_SERIALIZER_DEFS_H

#include <stdint.h>
#include "blueprint/blueprint_defs.h"

#define BLUEPRINT_SERIALIZER_MAGIC "BPGRPH01"
#define BLUEPRINT_SERIALIZER_MAGIC_LEN ((size_t)8U)
#define BLUEPRINT_SERIALIZER_FORMAT_VERSION ((uint32_t)1U)

typedef struct BlueprintDiskHeader {
    char magic[BLUEPRINT_SERIALIZER_MAGIC_LEN];
    uint32_t version;
    uint32_t node_count;
    uint32_t connection_count;
    uint32_t variable_count;
    uint32_t next_node_id;
} BlueprintDiskHeader;

#endif
