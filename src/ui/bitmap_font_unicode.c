#include "ui/bitmap_font_unicode.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "ui/bitmap_font_defs.h"
#include "ui/bitmap_font_unicode_defs.h"
#include "i18n/i18n_utf8.h"

const uint8_t *bitmap_font_unicode_rows(uint32_t codepoint)
{
    static const uint32_t keys[BITMAP_FONT_TURKISH_COUNT] = BITMAP_FONT_TURKISH_KEYS;
    static const uint8_t rows[BITMAP_FONT_TURKISH_COUNT][BITMAP_FONT_GLYPH_ROWS] = BITMAP_FONT_TURKISH_ROWS;
    uint32_t upper = i18n_utf8_codepoint_to_upper(codepoint, true);
    for (uint32_t index = U32_ZERO; index < BITMAP_FONT_TURKISH_COUNT; index += U32_ONE) {
        if (upper == keys[index]) { return rows[index]; }
    }
    return NULL;
}
