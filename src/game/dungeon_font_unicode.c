#include "game/dungeon_font_unicode.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "game/dungeon_font_defs.h"
#include "game/dungeon_font_unicode_defs.h"
#include "i18n/i18n_utf8.h"

const uint8_t *dungeon_font_unicode_rows(uint32_t codepoint)
{
    static const uint32_t keys[DUNGEON_FONT_TURKISH_COUNT] = DUNGEON_FONT_TURKISH_KEYS;
    static const uint8_t rows[DUNGEON_FONT_TURKISH_COUNT][DUNGEON_FONT_GLYPH_ROWS] = DUNGEON_FONT_TURKISH_ROWS;
    uint32_t upper = i18n_utf8_codepoint_to_upper(codepoint, true);
    for (uint32_t index = U32_ZERO; index < DUNGEON_FONT_TURKISH_COUNT; index += U32_ONE) {
        if (upper == keys[index]) { return rows[index]; }
    }
    return NULL;
}
