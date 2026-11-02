#include "game/dungeon_font.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/dungeon_font_unicode.h"
#include "game/dungeon_font_unicode_defs.h"
#include "i18n/i18n_utf8.h"

static const uint8_t GLYPH_LETTERS[DUNGEON_FONT_LETTERS_COUNT][DUNGEON_FONT_GLYPH_ROWS] = {
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_B, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_C, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_D, DUNGEON_FONT_HEX_B, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_B, DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_0}
};

static const uint8_t GLYPH_DIGITS[DUNGEON_FONT_DIGITS_COUNT][DUNGEON_FONT_GLYPH_ROWS] = {
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_C, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_F, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0},
    {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_7, DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0}
};

static const uint8_t *get_glyph(char ch)
{
    static const uint8_t GLYPH_EMPTY[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_COLON[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_MINUS[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_GT[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_LT[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_SLASH[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_1, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_8, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_DOT[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_EXCL[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_BL[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_BR[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_6, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_PCT[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_2, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_9, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_PIPE[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_AST[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_A, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};
    static const uint8_t GLYPH_PLUS[DUNGEON_FONT_GLYPH_ROWS] = {DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_E, DUNGEON_FONT_HEX_4, DUNGEON_FONT_HEX_0, DUNGEON_FONT_HEX_0};

    char upper = (ch >= DUNGEON_FONT_ASCII_LOWER_A && ch <= DUNGEON_FONT_ASCII_LOWER_Z) ?
                 (char)(ch - DUNGEON_FONT_CASE_DIFF) : ch;
    if (upper >= DUNGEON_FONT_ASCII_A && upper <= DUNGEON_FONT_ASCII_Z) {
        return GLYPH_LETTERS[(size_t)(upper - DUNGEON_FONT_ASCII_A)];
    }
    if (upper >= DUNGEON_FONT_ASCII_0 && upper <= DUNGEON_FONT_ASCII_9) {
        return GLYPH_DIGITS[(size_t)(upper - DUNGEON_FONT_ASCII_0)];
    }
    if (upper == DUNGEON_FONT_ASCII_COLON) return GLYPH_COLON;
    if (upper == DUNGEON_FONT_ASCII_MINUS) return GLYPH_MINUS;
    if (upper == DUNGEON_FONT_ASCII_GT) return GLYPH_GT;
    if (upper == DUNGEON_FONT_ASCII_LT) return GLYPH_LT;
    if (upper == DUNGEON_FONT_ASCII_SLASH) return GLYPH_SLASH;
    if (upper == DUNGEON_FONT_ASCII_DOT) return GLYPH_DOT;
    if (upper == DUNGEON_FONT_ASCII_EXCLAMATION) return GLYPH_EXCL;
    if (upper == DUNGEON_FONT_ASCII_BRACKET_LEFT) return GLYPH_BL;
    if (upper == DUNGEON_FONT_ASCII_BRACKET_RIGHT) return GLYPH_BR;
    if (upper == DUNGEON_FONT_ASCII_PERCENT) return GLYPH_PCT;
    if (upper == DUNGEON_FONT_ASCII_PIPE) return GLYPH_PIPE;
    if (upper == DUNGEON_FONT_ASCII_ASTERISK) return GLYPH_AST;
    if (upper == DUNGEON_FONT_ASCII_PLUS) return GLYPH_PLUS;
    return GLYPH_EMPTY;
}

void dungeon_font_draw_codepoint(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h,
    uint32_t codepoint, int32_t dest_x, int32_t dest_y, uint32_t color, int32_t scale)
{
    if (pixels == NULL || scale <= I32_ZERO || screen_w == U32_ZERO || screen_h == U32_ZERO ||
        screen_w > INT32_MAX || screen_h > INT32_MAX || (size_t)screen_w > SIZE_MAX / screen_h / sizeof(uint32_t)) { return; }
    const uint8_t *rows = codepoint <= DUNGEON_FONT_ASCII_MAX ? get_glyph((char)codepoint) : dungeon_font_unicode_rows(codepoint);
    if (rows == NULL) { return; }
    for (int32_t row = I32_ZERO; row < DUNGEON_FONT_CHAR_HEIGHT; row += (int32_t)U32_ONE) {
        for (int32_t column = I32_ZERO; column < DUNGEON_FONT_CHAR_WIDTH; column += (int32_t)U32_ONE) {
            uint8_t bit = (uint8_t)(DUNGEON_FONT_BIT_MASK_BASE << (DUNGEON_FONT_CHAR_WIDTH - (int32_t)U32_ONE - column));
            if ((rows[row] & bit) == U32_ZERO) { continue; }
            int64_t x0 = (int64_t)dest_x + (int64_t)column * scale;
            int64_t y0 = (int64_t)dest_y + (int64_t)row * scale;
            int64_t x1 = x0 + scale;
            int64_t y1 = y0 + scale;
            if (x0 < I32_ZERO) { x0 = I32_ZERO; }
            if (y0 < I32_ZERO) { y0 = I32_ZERO; }
            if (x1 > (int64_t)screen_w) { x1 = screen_w; }
            if (y1 > (int64_t)screen_h) { y1 = screen_h; }
            for (int64_t y = y0; y < y1; y += (int32_t)U32_ONE) {
                for (int64_t x = x0; x < x1; x += (int32_t)U32_ONE) {
                    pixels[(size_t)y * screen_w + (size_t)x] = color;
                }
            }
        }
    }
}

void dungeon_font_draw_char(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h,
    char ch, int32_t dest_x, int32_t dest_y, uint32_t color, int32_t scale)
{
    dungeon_font_draw_codepoint(pixels, screen_w, screen_h, (uint8_t)ch, dest_x, dest_y, color, scale);
}
void dungeon_font_draw_string(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const char *text,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale)
{
    if (pixels == NULL || text == NULL || scale <= (int32_t)U32_ZERO) {
        return;
    }
    StringView source = string_view_from_cstr(text);
    size_t offset = SIZE_ZERO;
    int64_t cursor = dest_x;
    while (offset < source.length_bytes && cursor < (int64_t)screen_w) {
        uint32_t codepoint = U32_ZERO;
        if (i18n_utf8_decode_next(source, &offset, &codepoint) != ENGINE_RESULT_OK) { return; }
        if (cursor >= INT32_MIN && cursor <= INT32_MAX) {
            dungeon_font_draw_codepoint(pixels, screen_w, screen_h, codepoint, (int32_t)cursor, dest_y, color, scale);
        }
        cursor += (int64_t)DUNGEON_FONT_TOTAL_ADVANCE * scale;
    }
}
void dungeon_font_draw_uint32(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    uint32_t value,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale)
{
    char buf[DUNGEON_FONT_UINT_BUF_SIZE] = {0};
    size_t pos = DUNGEON_FONT_UINT_BUF_MAX;
    buf[pos] = DUNGEON_FONT_HEX_0;
    if (value == U32_ZERO) {
        pos -= SIZE_ONE;
        buf[pos] = DUNGEON_FONT_ASCII_0;
    } else {
        uint32_t tmp = value;
        while (tmp > U32_ZERO && pos > SIZE_ZERO) {
            pos -= SIZE_ONE;
            buf[pos] = (char)(DUNGEON_FONT_ASCII_0 + (tmp % DUNGEON_FONT_BASE_TEN));
            tmp /= DUNGEON_FONT_BASE_TEN;
        }
    }
    dungeon_font_draw_string(pixels, screen_w, screen_h, &buf[pos], dest_x, dest_y, color, scale);
}

int32_t dungeon_font_string_width(const char *text, int32_t scale)
{
    if (text == NULL || scale <= (int32_t)U32_ZERO) {
        return (int32_t)U32_ZERO;
    }
    size_t count = SIZE_ZERO;
    if (i18n_utf8_count_codepoints(string_view_from_cstr(text), &count) != ENGINE_RESULT_OK) { return I32_ZERO; }
    int64_t advance = (int64_t)DUNGEON_FONT_TOTAL_ADVANCE * scale;
    if (count > (size_t)(INT32_MAX / advance)) { return INT32_MAX; }
    return (int32_t)((int64_t)count * advance);
}
