#include "assets/loader_font_atlas.h"
#include <math.h>
#include <string.h>

ENGINE_NODISCARD EngineResult loader_font_atlas_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_FONT_ATLAS;
    out_vtable->load_from_bytes = loader_font_atlas_load;
    out_vtable->unload_resource = loader_font_atlas_unload;
    out_vtable->can_hot_reload = loader_font_atlas_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t loader_font_read_u32(const uint8_t *p)
{
    return (uint32_t)p[FONT_INDEX_ZERO] |
           ((uint32_t)p[FONT_INDEX_ZERO + FONT_BYTE_OFFSET_1] << FONT_SHIFT_8) |
           ((uint32_t)p[FONT_INDEX_ZERO + FONT_BYTE_OFFSET_2] << FONT_SHIFT_16) |
           ((uint32_t)p[FONT_INDEX_ZERO + FONT_BYTE_OFFSET_3] << FONT_SHIFT_24);
}

static float loader_font_read_f32(const uint8_t *p)
{
    uint32_t u = loader_font_read_u32(p);
    float f = FONT_FLOAT_ZERO;
    memcpy(&f, &u, sizeof(float));
    return f;
}

ENGINE_NODISCARD EngineResult loader_font_atlas_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < FONT_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = loader_font_read_u32(&bytes[FONT_OFFSET_MAGIC]);
    if (magic != FONT_HEADER_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t width = loader_font_read_u32(&bytes[FONT_OFFSET_WIDTH]);
    uint32_t height = loader_font_read_u32(&bytes[FONT_OFFSET_HEIGHT]);
    float font_size = loader_font_read_f32(&bytes[FONT_OFFSET_SIZE]);
    uint32_t glyph_count = loader_font_read_u32(&bytes[FONT_OFFSET_COUNT]);

    if (width < FONT_MIN_DIMENSION || height < FONT_MIN_DIMENSION ||
        width > FONT_MAX_DIMENSION || height > FONT_MAX_DIMENSION ||
        glyph_count > FONT_MAX_GLYPHS || !isfinite(font_size) || font_size <= FONT_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t glyphs_bytes = (size_t)glyph_count * sizeof(GlyphMetric);
    size_t pixel_bytes = (size_t)width * (size_t)height;

    size_t expected_min = FONT_HEADER_SIZE + glyphs_bytes + pixel_bytes;
    if (byte_count < expected_min) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    size_t total_alloc = sizeof(AssetFontAtlas) + glyphs_bytes + pixel_bytes;
    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, FONT_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetFontAtlas *font = (AssetFontAtlas *)mem;
    font->atlas_width = width;
    font->atlas_height = height;
    font->font_size = font_size;
    font->glyph_count = glyph_count;
    font->atlas_pixel_bytes = pixel_bytes;

    uint8_t *payload = (uint8_t *)(font + FONT_SIZE_ONE);
    if (glyph_count > FONT_SIZE_ZERO) {
        font->glyphs = (GlyphMetric *)payload;
        memcpy(font->glyphs, &bytes[FONT_HEADER_SIZE], glyphs_bytes);
        payload += glyphs_bytes;

        for (uint32_t i = FONT_INDEX_ZERO; i < glyph_count; ++i) {
            const GlyphMetric *g = &font->glyphs[i];
            if (!isfinite(g->uv_min_x) || !isfinite(g->uv_min_y) || !isfinite(g->uv_max_x) || !isfinite(g->uv_max_y) ||
                !isfinite(g->width) || !isfinite(g->height) || !isfinite(g->bearing_x) || !isfinite(g->bearing_y) || !isfinite(g->advance_x) ||
                g->uv_min_x < FONT_UV_MIN || g->uv_min_y < FONT_UV_MIN ||
                g->uv_max_x > FONT_UV_MAX || g->uv_max_y > FONT_UV_MAX ||
                g->uv_max_x < g->uv_min_x || g->uv_max_y < g->uv_min_y ||
                g->width < FONT_FLOAT_ZERO || g->height < FONT_FLOAT_ZERO) {
                engine_result_ignore(allocator_free(allocator, mem, total_alloc));
                return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
            }
            for (uint32_t j = i + FONT_SIZE_ONE; j < glyph_count; ++j) {
                if (font->glyphs[j].codepoint == g->codepoint) {
                    engine_result_ignore(allocator_free(allocator, mem, total_alloc));
                    return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
                }
            }
        }
    } else {
        font->glyphs = NULL;
    }

    if (pixel_bytes > FONT_SIZE_ZERO) {
        font->atlas_pixels = payload;
        memcpy(font->atlas_pixels, &bytes[FONT_HEADER_SIZE + glyphs_bytes], pixel_bytes);
    } else {
        font->atlas_pixels = NULL;
    }

    *out_asset_data = font;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_font_atlas_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    AssetFontAtlas *font = (AssetFontAtlas *)asset_data;
    size_t glyphs_bytes = (size_t)font->glyph_count * sizeof(GlyphMetric);
    size_t total_alloc = sizeof(AssetFontAtlas) + glyphs_bytes + font->atlas_pixel_bytes;
    return allocator_free(allocator, asset_data, total_alloc);
}

bool loader_font_atlas_can_hot_reload(void)
{
    return true;
}

ENGINE_NODISCARD EngineResult asset_font_atlas_find_glyph(
    const AssetFontAtlas *font,
    uint32_t codepoint,
    GlyphMetric *out_metric)
{
    if (font == NULL || out_metric == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (uint32_t i = FONT_INDEX_ZERO; i < font->glyph_count; ++i) {
        if (font->glyphs[i].codepoint == codepoint) {
            *out_metric = font->glyphs[i];
            return ENGINE_RESULT_OK;
        }
    }

    return ENGINE_RESULT_ERR_NOT_FOUND;
}
