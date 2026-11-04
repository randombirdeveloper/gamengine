#include "scene/scene_json_reader.h"
#include <float.h>
#include <math.h>
#include <string.h>
#include "core/core_defs.h"

static bool is_space(char c)
{
    return c == SCENE_JSON_READER_CHAR_SPACE || c == SCENE_JSON_READER_CHAR_TAB || c == SCENE_JSON_READER_CHAR_CARRIAGE_RETURN || c == SCENE_JSON_READER_CHAR_NEWLINE;
}

static size_t skip_space(SceneJsonSlice slice, size_t index)
{
    while (index < slice.length && is_space(slice.data[index])) { index += SCENE_JSON_READER_SIZE_ONE; }
    return index;
}

static size_t scan_string(SceneJsonSlice slice, size_t index)
{
    index += SCENE_JSON_READER_SIZE_ONE;
    while (index < slice.length) {
        if (slice.data[index] == SCENE_JSON_READER_CHAR_ESCAPE && index + SCENE_JSON_READER_SIZE_ONE < slice.length) { index += SCENE_JSON_READER_SIZE_ONE; }
        else if (slice.data[index] == SCENE_JSON_READER_CHAR_QUOTE) { return index + SCENE_JSON_READER_SIZE_ONE; }
        index += SCENE_JSON_READER_SIZE_ONE;
    }
    return slice.length;
}

static size_t scan_container(SceneJsonSlice slice, size_t index, char open, char close)
{
    size_t depth = SCENE_JSON_READER_SIZE_ZERO;
    while (index < slice.length) {
        char c = slice.data[index];
        if (c == SCENE_JSON_READER_CHAR_QUOTE) { index = scan_string(slice, index); continue; }
        if (c == open) { depth += SCENE_JSON_READER_SIZE_ONE; }
        if (c == close) {
            depth -= SCENE_JSON_READER_SIZE_ONE;
            if (depth == SCENE_JSON_READER_SIZE_ZERO) { return index + SCENE_JSON_READER_SIZE_ONE; }
        }
        index += SCENE_JSON_READER_SIZE_ONE;
    }
    return slice.length;
}

static size_t scan_value_end(SceneJsonSlice slice, size_t index)
{
    char c = slice.data[index];
    if (c == SCENE_JSON_READER_CHAR_QUOTE) { return scan_string(slice, index); }
    if (c == SCENE_JSON_READER_CHAR_OBJECT_OPEN) { return scan_container(slice, index, SCENE_JSON_READER_CHAR_OBJECT_OPEN, SCENE_JSON_READER_CHAR_OBJECT_CLOSE); }
    if (c == SCENE_JSON_READER_CHAR_ARRAY_OPEN) { return scan_container(slice, index, SCENE_JSON_READER_CHAR_ARRAY_OPEN, SCENE_JSON_READER_CHAR_ARRAY_CLOSE); }
    while (index < slice.length && slice.data[index] != SCENE_JSON_READER_CHAR_COMMA && slice.data[index] != SCENE_JSON_READER_CHAR_OBJECT_CLOSE) { index += SCENE_JSON_READER_SIZE_ONE; }
    while (index > SCENE_JSON_READER_SIZE_ZERO && is_space(slice.data[index - SCENE_JSON_READER_SIZE_ONE])) { index -= SCENE_JSON_READER_SIZE_ONE; }
    return index;
}

bool scene_json_slice_equals(SceneJsonSlice slice, const char *text)
{
    if (slice.data == NULL || text == NULL) { return false; }
    size_t length = strlen(text);
    return slice.length == length && strncmp(slice.data, text, length) == I32_ZERO;
}

bool scene_json_slice_contains(SceneJsonSlice slice, const char *text)
{
    if (slice.data == NULL || text == NULL) { return false; }
    size_t length = strlen(text);
    for (size_t index = SCENE_JSON_READER_SIZE_ZERO; length > SCENE_JSON_READER_SIZE_ZERO && index + length <= slice.length; index += SCENE_JSON_READER_SIZE_ONE) {
        if (strncmp(slice.data + index, text, length) == I32_ZERO) { return true; }
    }
    return false;
}

bool scene_json_find_value(SceneJsonSlice object, const char *key, SceneJsonSlice *out_value)
{
    if (object.data == NULL || key == NULL || out_value == NULL) { return false; }
    size_t key_length = strlen(key), depth = SCENE_JSON_READER_SIZE_ZERO;
    for (size_t index = SCENE_JSON_READER_SIZE_ZERO; index < object.length;) {
        char c = object.data[index];
        if (c == SCENE_JSON_READER_CHAR_OBJECT_OPEN || c == SCENE_JSON_READER_CHAR_ARRAY_OPEN) { depth += SCENE_JSON_READER_SIZE_ONE; index += SCENE_JSON_READER_SIZE_ONE; continue; }
        if (c == SCENE_JSON_READER_CHAR_OBJECT_CLOSE || c == SCENE_JSON_READER_CHAR_ARRAY_CLOSE) { depth -= SCENE_JSON_READER_SIZE_ONE; index += SCENE_JSON_READER_SIZE_ONE; continue; }
        if (c != SCENE_JSON_READER_CHAR_QUOTE) { index += SCENE_JSON_READER_SIZE_ONE; continue; }
        size_t end = scan_string(object, index);
        bool match = depth == SCENE_JSON_READER_SIZE_ONE && end == index + key_length + SCENE_JSON_READER_SIZE_TWO && strncmp(object.data + index + SCENE_JSON_READER_SIZE_ONE, key, key_length) == I32_ZERO;
        index = skip_space(object, end);
        if (!match || index >= object.length || object.data[index] != SCENE_JSON_READER_CHAR_COLON) { continue; }
        index = skip_space(object, index + SCENE_JSON_READER_SIZE_ONE);
        if (index >= object.length) { return false; }
        size_t value_end = scan_value_end(object, index);
        if (object.data[index] == SCENE_JSON_READER_CHAR_QUOTE) { index += SCENE_JSON_READER_SIZE_ONE; value_end -= SCENE_JSON_READER_SIZE_ONE; }
        *out_value = (SceneJsonSlice){ object.data + index, value_end - index };
        return true;
    }
    return false;
}

bool scene_json_find_value_offsets(const char *object, size_t length, const char *key, size_t *out_start, size_t *out_length)
{
    if (object == NULL || out_start == NULL || out_length == NULL) { return false; }
    SceneJsonSlice value = {0};
    if (!scene_json_find_value((SceneJsonSlice){ object, length }, key, &value)) { return false; }
    *out_start = (size_t)(value.data - object);
    *out_length = value.length;
    return true;
}

bool scene_json_find_array(SceneJsonSlice object, const char *key, SceneJsonSlice *out_array)
{
    SceneJsonSlice value = {0};
    if (!scene_json_find_value(object, key, &value) || value.length < SCENE_JSON_READER_SIZE_TWO || value.data[INDEX_FIRST] != SCENE_JSON_READER_CHAR_ARRAY_OPEN) { return false; }
    *out_array = (SceneJsonSlice){ value.data + SCENE_JSON_READER_SIZE_ONE, value.length - SCENE_JSON_READER_SIZE_TWO };
    return true;
}

EngineResult scene_json_next_object(SceneJsonSlice array, size_t *cursor, SceneJsonSlice *out_object)
{
    if (array.data == NULL || cursor == NULL || out_object == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t index = skip_space(array, *cursor);
    while (index < array.length && array.data[index] == SCENE_JSON_READER_CHAR_COMMA) { index = skip_space(array, index + SCENE_JSON_READER_SIZE_ONE); }
    if (index >= array.length) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    if (array.data[index] != SCENE_JSON_READER_CHAR_OBJECT_OPEN) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    size_t end = scan_container(array, index, SCENE_JSON_READER_CHAR_OBJECT_OPEN, SCENE_JSON_READER_CHAR_OBJECT_CLOSE);
    if (end <= index || end > array.length || array.data[end - SCENE_JSON_READER_SIZE_ONE] != SCENE_JSON_READER_CHAR_OBJECT_CLOSE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    *out_object = (SceneJsonSlice){ array.data + index, end - index };
    *cursor = end;
    return ENGINE_RESULT_OK;
}

EngineResult scene_json_parse_u32(SceneJsonSlice value, uint32_t *out_value)
{
    if (value.data == NULL || out_value == NULL || value.length == SCENE_JSON_READER_SIZE_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t parsed = SCENE_JSON_READER_U32_ZERO;
    for (size_t index = SCENE_JSON_READER_SIZE_ZERO; index < value.length; index += SCENE_JSON_READER_SIZE_ONE) {
        char c = value.data[index];
        if (c < SCENE_JSON_READER_CHAR_ZERO || c > SCENE_JSON_READER_CHAR_NINE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        uint32_t digit = (uint32_t)(c - SCENE_JSON_READER_CHAR_ZERO);
        if (parsed > (SCENE_JSON_READER_U32_MAX - digit) / SCENE_JSON_READER_DECIMAL_BASE) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
        parsed = (parsed * SCENE_JSON_READER_DECIMAL_BASE) + digit;
    }
    *out_value = parsed;
    return ENGINE_RESULT_OK;
}

EngineResult scene_json_parse_f32(SceneJsonSlice value, float *out_value)
{
    if (value.data == NULL || out_value == NULL || value.length == SCENE_JSON_READER_SIZE_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool negative = value.data[INDEX_FIRST] == SCENE_JSON_READER_CHAR_MINUS;
    size_t index = (negative || value.data[INDEX_FIRST] == SCENE_JSON_READER_CHAR_PLUS) ? SCENE_JSON_READER_SIZE_ONE : SCENE_JSON_READER_SIZE_ZERO;
    double parsed = SCENE_JSON_READER_F64_ZERO, divisor = SCENE_JSON_READER_F64_ONE;
    bool digit_seen = false, fraction = false;
    for (; index < value.length && value.data[index] != SCENE_JSON_READER_CHAR_EXP_LOWER && value.data[index] != SCENE_JSON_READER_CHAR_EXP_UPPER; index += SCENE_JSON_READER_SIZE_ONE) {
        char c = value.data[index];
        if (c == SCENE_JSON_READER_CHAR_DOT && !fraction) { fraction = true; continue; }
        if (c < SCENE_JSON_READER_CHAR_ZERO || c > SCENE_JSON_READER_CHAR_NINE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        digit_seen = true;
        if (fraction) { divisor *= (double)SCENE_JSON_READER_F32_BASE; parsed += (double)(c - SCENE_JSON_READER_CHAR_ZERO) / divisor; }
        else { parsed = (parsed * (double)SCENE_JSON_READER_F32_BASE) + (double)(c - SCENE_JSON_READER_CHAR_ZERO); }
    }
    int exponent = SCENE_JSON_READER_I32_ZERO, exponent_sign = SCENE_JSON_READER_I32_ONE;
    if (index < value.length) {
        index += SCENE_JSON_READER_SIZE_ONE;
        if (index < value.length && (value.data[index] == SCENE_JSON_READER_CHAR_MINUS || value.data[index] == SCENE_JSON_READER_CHAR_PLUS)) { exponent_sign = value.data[index++] == SCENE_JSON_READER_CHAR_MINUS ? SCENE_JSON_READER_I32_NEG_ONE : SCENE_JSON_READER_I32_ONE; }
        if (index >= value.length) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        for (; index < value.length; index += SCENE_JSON_READER_SIZE_ONE) {
            char c = value.data[index];
            if (c < SCENE_JSON_READER_CHAR_ZERO || c > SCENE_JSON_READER_CHAR_NINE) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
            exponent = (exponent * (int)SCENE_JSON_READER_DECIMAL_BASE) + (int)(c - SCENE_JSON_READER_CHAR_ZERO);
        }
    }
    parsed *= pow((double)SCENE_JSON_READER_F32_BASE, (double)(exponent * exponent_sign));
    if (!digit_seen || !isfinite(parsed) || parsed > (double)FLT_MAX || parsed < -(double)FLT_MAX) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    *out_value = (float)(negative ? -parsed : parsed);
    return ENGINE_RESULT_OK;
}

EngineResult scene_json_parse_bool(SceneJsonSlice value, bool *out_value)
{
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (scene_json_slice_equals(value, SCENE_JSON_READER_TRUE)) { *out_value = true; return ENGINE_RESULT_OK; }
    if (scene_json_slice_equals(value, SCENE_JSON_READER_FALSE)) { *out_value = false; return ENGINE_RESULT_OK; }
    return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}

EngineResult scene_json_find_f32(SceneJsonSlice object, const char *key, float fallback, float *out_value)
{
    SceneJsonSlice value = {0};
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!scene_json_find_value(object, key, &value)) { *out_value = fallback; return ENGINE_RESULT_OK; }
    return scene_json_parse_f32(value, out_value);
}

EngineResult scene_json_find_u32(SceneJsonSlice object, const char *key, uint32_t fallback, uint32_t *out_value)
{
    SceneJsonSlice value = {0};
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!scene_json_find_value(object, key, &value)) { *out_value = fallback; return ENGINE_RESULT_OK; }
    return scene_json_parse_u32(value, out_value);
}

EngineResult scene_json_find_bool(SceneJsonSlice object, const char *key, bool fallback, bool *out_value)
{
    SceneJsonSlice value = {0};
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!scene_json_find_value(object, key, &value)) { *out_value = fallback; return ENGINE_RESULT_OK; }
    return scene_json_parse_bool(value, out_value);
}

EngineResult scene_json_find_vec3(SceneJsonSlice object, const char *key_x, const char *key_y, const char *key_z, Vec3 fallback, Vec3 *out_value)
{
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult result = scene_json_find_f32(object, key_x, fallback.x, &out_value->x);
    if (result == ENGINE_RESULT_OK) { result = scene_json_find_f32(object, key_y, fallback.y, &out_value->y); }
    if (result == ENGINE_RESULT_OK) { result = scene_json_find_f32(object, key_z, fallback.z, &out_value->z); }
    return result;
}

float scene_json_find_f32_or(const char *object, size_t length, const char *key, float fallback)
{
    float value = fallback;
    engine_result_ignore(scene_json_find_f32((SceneJsonSlice){ object, length }, key, fallback, &value));
    return value;
}

Vec3 scene_json_find_vec3_or(const char *object, size_t length, const char *key_x, const char *key_y, const char *key_z, Vec3 fallback)
{
    Vec3 value = fallback;
    engine_result_ignore(scene_json_find_vec3((SceneJsonSlice){ object, length }, key_x, key_y, key_z, fallback, &value));
    return value;
}
