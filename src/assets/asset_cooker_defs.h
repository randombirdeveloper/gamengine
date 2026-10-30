#ifndef ASSETS_ASSET_COOKER_DEFS_H
#define ASSETS_ASSET_COOKER_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "vfs/vfs_defs.h"

#define ASSET_COOKER_MAX_ENTRIES ((size_t)256U)
#define ASSET_COOKER_MAX_PATH_BYTES ((size_t)128U)

#define ASSET_COOKER_U32_ZERO ((uint32_t)0U)
#define ASSET_COOKER_U32_ONE ((uint32_t)1U)
#define ASSET_COOKER_U64_ZERO ((uint64_t)0ULL)

#define ASSET_COOKER_SIZE_ZERO ((size_t)0U)
#define ASSET_COOKER_SIZE_ONE ((size_t)1U)

#define ASSET_COOKER_CHAR_NULL '\0'

#endif
