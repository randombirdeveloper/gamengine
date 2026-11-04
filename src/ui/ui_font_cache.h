#ifndef UI_UI_FONT_CACHE_H
#define UI_UI_FONT_CACHE_H

#include <stdbool.h>
#include "assets/asset_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ui/ui_font_cache_defs.h"

typedef struct UiFontCache {
    const AssetFontAtlas *font;
    uint32_t font_generation;
    uint32_t locale_generation;
    bool is_valid;
    GlyphMetric fast_table[UI_FONT_CACHE_FAST_CAPACITY];
    bool fast_present[UI_FONT_CACHE_FAST_CAPACITY];
} UiFontCache;

ENGINE_NODISCARD EngineResult ui_font_cache_init(
    UiFontCache *cache,
    const AssetFontAtlas *font,
    uint32_t font_generation,
    uint32_t locale_generation);

ENGINE_NODISCARD EngineResult ui_font_cache_update_generation(
    UiFontCache *cache,
    const AssetFontAtlas *font,
    uint32_t font_generation,
    uint32_t locale_generation);

bool ui_font_cache_is_stale(
    const UiFontCache *cache,
    uint32_t font_generation,
    uint32_t locale_generation);

ENGINE_NODISCARD EngineResult ui_font_cache_find_glyph(
    const UiFontCache *cache,
    uint32_t codepoint,
    uint32_t font_generation,
    uint32_t locale_generation,
    GlyphMetric *out_metric);

#endif
