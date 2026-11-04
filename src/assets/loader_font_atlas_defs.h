#ifndef ASSETS_LOADER_FONT_ATLAS_DEFS_H
#define ASSETS_LOADER_FONT_ATLAS_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "assets/asset_defs.h"

#define FONT_HEADER_MAGIC (0x464F4E54U)
#define FONT_HEADER_SIZE (20U)

#define FONT_OFFSET_MAGIC (0U)
#define FONT_OFFSET_WIDTH (4U)
#define FONT_OFFSET_HEIGHT (8U)
#define FONT_OFFSET_SIZE (12U)
#define FONT_OFFSET_COUNT (16U)

#define FONT_MAX_GLYPHS (2048U)
#define FONT_MAX_DIMENSION (8192U)
#define FONT_MIN_DIMENSION (1U)
#define FONT_UV_MIN (0.0f)
#define FONT_UV_MAX (1.0f)

#define FONT_ALIGN_DEFAULT (_Alignof(AssetFontAtlas))
#define FONT_INDEX_ZERO (0U)
#define FONT_SIZE_ZERO (0U)
#define FONT_SIZE_ONE (1U)

#define FONT_SHIFT_8 (8U)
#define FONT_SHIFT_16 (16U)
#define FONT_SHIFT_24 (24U)
#define FONT_BYTE_OFFSET_1 (1U)
#define FONT_BYTE_OFFSET_2 (2U)
#define FONT_BYTE_OFFSET_3 (3U)
#define FONT_FLOAT_ZERO (0.0f)

#endif
