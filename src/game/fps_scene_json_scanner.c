#include "game/fps_scene_json_scanner.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"

bool fps_scene_json_slice_contains(const char *s, size_t slen, const char *needle)
{
    if (s == NULL || needle == NULL) { return false; }
    size_t nlen = strlen(needle);
    if (nlen == SIZE_ZERO || slen < nlen) { return false; }
    for (size_t i = SIZE_ZERO; i + nlen <= slen; i += SIZE_ONE) {
        if (strncmp(s + i, needle, nlen) == I32_ZERO) { return true; }
    }
    return false;
}

bool fps_scene_json_slice_equals(const char *s, size_t slen, const char *target)
{
    if (s == NULL || target == NULL) { return false; }
    size_t tlen = strlen(target);
    return (slen == tlen) && (strncmp(s, target, tlen) == I32_ZERO);
}

float fps_scene_json_parse_float(const char *str, size_t len)
{
    if (str == NULL || len == SIZE_ZERO) { return FPS_F32_ZERO; }
    bool neg = (str[INDEX_FIRST] == FPS_JSON_CHAR_MINUS);
    size_t idx = (neg || str[INDEX_FIRST] == FPS_JSON_CHAR_PLUS) ? SIZE_ONE : SIZE_ZERO;
    float val = FPS_F32_ZERO;
    while (idx < len && str[idx] >= FPS_JSON_CHAR_ZERO && str[idx] <= FPS_JSON_CHAR_NINE) {
        val = (val * FPS_JSON_DECIMAL_BASE) + (float)(str[idx] - FPS_JSON_CHAR_ZERO);
        idx += SIZE_ONE;
    }
    if (idx < len && str[idx] == FPS_JSON_CHAR_DOT) {
        idx += SIZE_ONE;
        float div = FPS_JSON_DECIMAL_BASE;
        while (idx < len && str[idx] >= FPS_JSON_CHAR_ZERO && str[idx] <= FPS_JSON_CHAR_NINE) {
            val += (float)(str[idx] - FPS_JSON_CHAR_ZERO) / div;
            div *= FPS_JSON_DECIMAL_BASE;
            idx += SIZE_ONE;
        }
    }
    if (idx < len && (str[idx] == FPS_JSON_CHAR_EXP_LOWER || str[idx] == FPS_JSON_CHAR_EXP_UPPER)) {
        idx += SIZE_ONE;
        bool exp_neg = (idx < len && str[idx] == FPS_JSON_CHAR_MINUS);
        if (exp_neg || (idx < len && str[idx] == FPS_JSON_CHAR_PLUS)) { idx += SIZE_ONE; }
        float p = FPS_F32_ZERO;
        while (idx < len && str[idx] >= FPS_JSON_CHAR_ZERO && str[idx] <= FPS_JSON_CHAR_NINE) {
            p = (p * FPS_JSON_DECIMAL_BASE) + (float)(str[idx] - FPS_JSON_CHAR_ZERO);
            idx += SIZE_ONE;
        }
        val = val * powf(FPS_JSON_DECIMAL_BASE, exp_neg ? -p : p);
    }
    return neg ? -val : val;
}

bool fps_scene_json_find_key(const char *b, size_t blen, const char *key, size_t *out_s, size_t *out_l)
{
    size_t klen = strlen(key);
    for (size_t i = SIZE_ZERO; i + klen + FPS_U32_THREE < blen; i += SIZE_ONE) {
        if (b[i] != FPS_JSON_CHAR_QUOTE || strncmp(b + i + SIZE_ONE, key, klen) != I32_ZERO || b[i + SIZE_ONE + klen] != FPS_JSON_CHAR_QUOTE) { continue; }
        size_t p = i + SIZE_ONE + klen + SIZE_ONE;
        while (p < blen && (b[p] == FPS_JSON_CHAR_SPACE || b[p] == FPS_JSON_CHAR_COLON)) { p += SIZE_ONE; }
        if (p >= blen) { return false; }
        if (b[p] == FPS_JSON_CHAR_QUOTE) {
            p += SIZE_ONE;
            *out_s = p;
            while (p < blen && b[p] != FPS_JSON_CHAR_QUOTE) {
                p += (b[p] == FPS_JSON_CHAR_BACKSLASH && p + SIZE_ONE < blen) ? SIZE_TWO : SIZE_ONE;
            }
            *out_l = p - *out_s;
            return (*out_l > SIZE_ZERO);
        }
        *out_s = p;
        while (p < blen && b[p] != FPS_JSON_CHAR_COMMA && b[p] != FPS_JSON_CHAR_BRACE_CLOSE && b[p] != FPS_JSON_CHAR_SPACE) { p += SIZE_ONE; }
        if ((p - *out_s) == FPS_JSON_NULL_LEN && strncmp(b + *out_s, FPS_JSON_STR_NULL, FPS_JSON_NULL_LEN) == I32_ZERO) { return false; }
        *out_l = p - *out_s;
        return (*out_l > SIZE_ZERO);
    }
    return false;
}

size_t fps_scene_json_entity_own_len(const char *b, size_t blen)
{
    size_t klen = strlen(FPS_JSON_KEY_CHILDREN);
    for (size_t i = SIZE_ZERO; i + klen + FPS_U32_TWO < blen; i += SIZE_ONE) {
        if (b[i] == FPS_JSON_CHAR_QUOTE && strncmp(b + i + SIZE_ONE, FPS_JSON_KEY_CHILDREN, klen) == I32_ZERO && b[i + SIZE_ONE + klen] == FPS_JSON_CHAR_QUOTE) {
            return i;
        }
    }
    return blen;
}

float fps_scene_json_find_f32(const char *b, size_t blen, const char *key, float fallback)
{
    size_t s = SIZE_ZERO, l = SIZE_ZERO;
    return fps_scene_json_find_key(b, blen, key, &s, &l) ? fps_scene_json_parse_float(b + s, l) : fallback;
}

Vec3 fps_scene_json_find_v3(const char *b, size_t blen, const char *kx, const char *ky, const char *kz, Vec3 def)
{
    return vec3_create(fps_scene_json_find_f32(b, blen, kx, def.x), fps_scene_json_find_f32(b, blen, ky, def.y), fps_scene_json_find_f32(b, blen, kz, def.z));
}
