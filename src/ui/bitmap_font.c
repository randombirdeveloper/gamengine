#include "ui/bitmap_font.h"
#include <string.h>
#include "core/core_defs.h"
#include "ui/bitmap_font_unicode.h"
#include "ui/bitmap_font_unicode_defs.h"
#include "i18n/i18n_utf8.h"

static const uint8_t GLYPH_LETTERS[BITMAP_FONT_LETTERS_COUNT][BITMAP_FONT_GLYPH_ROWS] = {
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_B, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_C, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_D, BITMAP_FONT_HEX_B, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_B, BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_0}
};

static const uint8_t GLYPH_DIGITS[BITMAP_FONT_DIGITS_COUNT][BITMAP_FONT_GLYPH_ROWS] = {
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_C, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_F, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0},
    {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_7, BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0}
};

static const uint8_t *get_glyph(char ch)
{
    static const uint8_t GLYPH_EMPTY[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_COLON[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_MINUS[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_GT[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_LT[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_SLASH[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_1, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_8, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_DOT[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_EXCL[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_BL[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_BR[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_6, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_PCT[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_2, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_9, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_PIPE[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_AST[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_A, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};
    static const uint8_t GLYPH_PLUS[BITMAP_FONT_GLYPH_ROWS] = {BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_E, BITMAP_FONT_HEX_4, BITMAP_FONT_HEX_0, BITMAP_FONT_HEX_0};

    char upper = (ch >= BITMAP_FONT_ASCII_LOWER_A && ch <= BITMAP_FONT_ASCII_LOWER_Z) ?
                 (char)(ch - BITMAP_FONT_CASE_DIFF) : ch;
    if (upper >= BITMAP_FONT_ASCII_A && upper <= BITMAP_FONT_ASCII_Z) {
        return GLYPH_LETTERS[(size_t)(upper - BITMAP_FONT_ASCII_A)];
    }
    if (upper >= BITMAP_FONT_ASCII_0 && upper <= BITMAP_FONT_ASCII_9) {
        return GLYPH_DIGITS[(size_t)(upper - BITMAP_FONT_ASCII_0)];
    }
    if (upper == BITMAP_FONT_ASCII_COLON) return GLYPH_COLON;
    if (upper == BITMAP_FONT_ASCII_MINUS) return GLYPH_MINUS;
    if (upper == BITMAP_FONT_ASCII_GT) return GLYPH_GT;
    if (upper == BITMAP_FONT_ASCII_LT) return GLYPH_LT;
    if (upper == BITMAP_FONT_ASCII_SLASH) return GLYPH_SLASH;
    if (upper == BITMAP_FONT_ASCII_DOT) return GLYPH_DOT;
    if (upper == BITMAP_FONT_ASCII_EXCLAMATION) return GLYPH_EXCL;
    if (upper == BITMAP_FONT_ASCII_BRACKET_LEFT) return GLYPH_BL;
    if (upper == BITMAP_FONT_ASCII_BRACKET_RIGHT) return GLYPH_BR;
    if (upper == BITMAP_FONT_ASCII_PERCENT) return GLYPH_PCT;
    if (upper == BITMAP_FONT_ASCII_PIPE) return GLYPH_PIPE;
    if (upper == BITMAP_FONT_ASCII_ASTERISK) return GLYPH_AST;
    if (upper == BITMAP_FONT_ASCII_PLUS) return GLYPH_PLUS;
    return GLYPH_EMPTY;
}

void bitmap_font_draw_codepoint(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h,
    uint32_t codepoint, int32_t dest_x, int32_t dest_y, uint32_t color, int32_t scale)
{
    if (pixels == NULL || scale <= I32_ZERO || screen_w == U32_ZERO || screen_h == U32_ZERO ||
        screen_w > INT32_MAX || screen_h > INT32_MAX || (size_t)screen_w > SIZE_MAX / screen_h / sizeof(uint32_t)) { return; }
    const uint8_t *rows = codepoint <= BITMAP_FONT_ASCII_MAX ? get_glyph((char)codepoint) : bitmap_font_unicode_rows(codepoint);
    if (rows == NULL) { return; }
    for (int32_t row = I32_ZERO; row < BITMAP_FONT_CHAR_HEIGHT; row += (int32_t)U32_ONE) {
        for (int32_t column = I32_ZERO; column < BITMAP_FONT_CHAR_WIDTH; column += (int32_t)U32_ONE) {
            uint8_t bit = (uint8_t)(BITMAP_FONT_BIT_MASK_BASE << (BITMAP_FONT_CHAR_WIDTH - (int32_t)U32_ONE - column));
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

void bitmap_font_draw_char(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h,
    char ch, int32_t dest_x, int32_t dest_y, uint32_t color, int32_t scale)
{
    bitmap_font_draw_codepoint(pixels, screen_w, screen_h, (uint8_t)ch, dest_x, dest_y, color, scale);
}
void bitmap_font_draw_string(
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
            bitmap_font_draw_codepoint(pixels, screen_w, screen_h, codepoint, (int32_t)cursor, dest_y, color, scale);
        }
        cursor += (int64_t)BITMAP_FONT_TOTAL_ADVANCE * scale;
    }
}
void bitmap_font_draw_uint32(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    uint32_t value,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale)
{
    char buf[BITMAP_FONT_UINT_BUF_SIZE] = {0};
    size_t pos = BITMAP_FONT_UINT_BUF_MAX;
    buf[pos] = BITMAP_FONT_HEX_0;
    if (value == U32_ZERO) {
        pos -= SIZE_ONE;
        buf[pos] = BITMAP_FONT_ASCII_0;
    } else {
        uint32_t tmp = value;
        while (tmp > U32_ZERO && pos > SIZE_ZERO) {
            pos -= SIZE_ONE;
            buf[pos] = (char)(BITMAP_FONT_ASCII_0 + (tmp % BITMAP_FONT_BASE_TEN));
            tmp /= BITMAP_FONT_BASE_TEN;
        }
    }
    bitmap_font_draw_string(pixels, screen_w, screen_h, &buf[pos], dest_x, dest_y, color, scale);
}

int32_t bitmap_font_string_width(const char *text, int32_t scale)
{
    if (text == NULL || scale <= (int32_t)U32_ZERO) {
        return (int32_t)U32_ZERO;
    }
    size_t count = SIZE_ZERO;
    if (i18n_utf8_count_codepoints(string_view_from_cstr(text), &count) != ENGINE_RESULT_OK) { return I32_ZERO; }
    int64_t advance = (int64_t)BITMAP_FONT_TOTAL_ADVANCE * scale;
    if (count > (size_t)(INT32_MAX / advance)) { return INT32_MAX; }
    return (int32_t)((int64_t)count * advance);
}
