#include "ui/ui_font_cache.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"

static uint32_t map_turkish_codepoint(uint32_t cp)
{
    static const uint32_t TURKISH_CPS[UI_FONT_CACHE_TURKISH_COUNT] = {
        UI_CODEPOINT_TURKISH_UPPER_C, UI_CODEPOINT_TURKISH_LOWER_C,
        UI_CODEPOINT_TURKISH_UPPER_G, UI_CODEPOINT_TURKISH_LOWER_G,
        UI_CODEPOINT_TURKISH_UPPER_I, UI_CODEPOINT_TURKISH_LOWER_I,
        UI_CODEPOINT_TURKISH_UPPER_O, UI_CODEPOINT_TURKISH_LOWER_O,
        UI_CODEPOINT_TURKISH_UPPER_S, UI_CODEPOINT_TURKISH_LOWER_S,
        UI_CODEPOINT_TURKISH_UPPER_U, UI_CODEPOINT_TURKISH_LOWER_U
    };
    for (uint32_t i = UI_FONT_CACHE_INDEX_ZERO; i < UI_FONT_CACHE_TURKISH_COUNT; ++i) {
        if (TURKISH_CPS[i] == cp) {
            return UI_FONT_CACHE_ASCII_COUNT + i;
        }
    }
    return UI_FONT_CACHE_INDEX_INVALID;
}

static uint32_t map_codepoint_to_index(uint32_t cp)
{
    if (cp < UI_FONT_CACHE_ASCII_COUNT) {
        return cp;
    }
    return map_turkish_codepoint(cp);
}

static void populate_fast_table(UiFontCache *cache)
{
    if (cache == NULL || cache->font == NULL) {
        return;
    }
    memset(cache->fast_present, UI_FONT_CACHE_BYTE_ZERO, sizeof(cache->fast_present));
    memset(cache->fast_table, UI_FONT_CACHE_BYTE_ZERO, sizeof(cache->fast_table));

    for (uint32_t i = UI_FONT_CACHE_INDEX_ZERO; i < cache->font->glyph_count; ++i) {
        const GlyphMetric *gm = &cache->font->glyphs[i];
        uint32_t slot = map_codepoint_to_index(gm->codepoint);
        if (slot != UI_FONT_CACHE_INDEX_INVALID && slot < UI_FONT_CACHE_FAST_CAPACITY) {
            cache->fast_table[slot] = *gm;
            cache->fast_present[slot] = true;
        }
    }
}

EngineResult ui_font_cache_init(
    UiFontCache *cache,
    const AssetFontAtlas *font,
    uint32_t font_generation,
    uint32_t locale_generation)
{
    if (cache == NULL || font == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    cache->font = font;
    cache->font_generation = font_generation;
    cache->locale_generation = locale_generation;
    cache->is_valid = true;
    populate_fast_table(cache);
    return ENGINE_RESULT_OK;
}

EngineResult ui_font_cache_update_generation(
    UiFontCache *cache,
    const AssetFontAtlas *font,
    uint32_t font_generation,
    uint32_t locale_generation)
{
    if (cache == NULL || font == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    cache->font = font;
    cache->font_generation = font_generation;
    cache->locale_generation = locale_generation;
    cache->is_valid = true;
    populate_fast_table(cache);
    return ENGINE_RESULT_OK;
}

bool ui_font_cache_is_stale(
    const UiFontCache *cache,
    uint32_t font_generation,
    uint32_t locale_generation)
{
    if (cache == NULL || !cache->is_valid) {
        return true;
    }
    return (cache->font_generation != font_generation || cache->locale_generation != locale_generation);
}

EngineResult ui_font_cache_find_glyph(
    const UiFontCache *cache,
    uint32_t codepoint,
    uint32_t font_generation,
    uint32_t locale_generation,
    GlyphMetric *out_metric)
{
    if (cache == NULL || out_metric == NULL || !cache->is_valid) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (cache->font_generation != font_generation || cache->locale_generation != locale_generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    uint32_t slot = map_codepoint_to_index(codepoint);
    if (slot != UI_FONT_CACHE_INDEX_INVALID && slot < UI_FONT_CACHE_FAST_CAPACITY && cache->fast_present[slot]) {
        *out_metric = cache->fast_table[slot];
        return ENGINE_RESULT_OK;
    }
    return asset_font_atlas_find_glyph(cache->font, codepoint, out_metric);
}
