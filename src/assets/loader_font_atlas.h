#ifndef ASSETS_LOADER_FONT_ATLAS_H
#define ASSETS_LOADER_FONT_ATLAS_H

#include "assets/asset_defs.h"
#include "assets/loader_font_atlas_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_font_atlas_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_font_atlas_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

ENGINE_NODISCARD EngineResult loader_font_atlas_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_font_atlas_can_hot_reload(void);

ENGINE_NODISCARD EngineResult asset_font_atlas_find_glyph(
    const AssetFontAtlas *font,
    uint32_t codepoint,
    GlyphMetric *out_metric);

#endif
