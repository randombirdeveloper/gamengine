#include "assets/mesh_obj_loader.h"
#include <math.h>
#include "core/core_defs.h"

static bool is_whitespace(char c)
{
    return c == MESH_OBJ_CHAR_SPACE || c == MESH_OBJ_CHAR_TAB ||
        c == MESH_OBJ_CHAR_CR || c == MESH_OBJ_CHAR_NEWLINE;
}

static const char *skip_whitespace(const char *p, const char *end)
{
    while (p < end && is_whitespace(*p)) { p++; }
    return p;
}

static bool is_digit(char c)
{
    return c >= MESH_OBJ_CHAR_DIGIT_0 && c <= MESH_OBJ_CHAR_DIGIT_9;
}

static bool parse_float(const char **cursor, const char *end, float *out)
{
    const char *p = skip_whitespace(*cursor, end);
    float sign = MESH_OBJ_FLOAT_ONE;
    if (p < end && (*p == MESH_OBJ_CHAR_MINUS || *p == MESH_OBJ_CHAR_PLUS)) {
        if (*p == MESH_OBJ_CHAR_MINUS) { sign = -sign; }
        p++;
    }
    double value = MESH_OBJ_DOUBLE_ZERO;
    bool digit = false;
    while (p < end && is_digit(*p)) {
        value = value * MESH_OBJ_DOUBLE_TEN + (double)(*p++ - MESH_OBJ_CHAR_DIGIT_0);
        digit = true;
    }
    if (p < end && *p == MESH_OBJ_CHAR_DOT) {
        p++;
        double place = MESH_OBJ_DOUBLE_ONE;
        while (p < end && is_digit(*p)) {
            place /= MESH_OBJ_DOUBLE_TEN;
            value += (double)(*p++ - MESH_OBJ_CHAR_DIGIT_0) * place;
            digit = true;
        }
    }
    if (!digit) { return false; }
    if (p < end && (*p == MESH_OBJ_CHAR_EXPONENT || *p == MESH_OBJ_CHAR_EXPONENT_UPPER)) {
        p++;
        int32_t exponent = MESH_OBJ_I32_ZERO;
        int32_t direction = MESH_OBJ_I32_ONE;
        if (p < end && (*p == MESH_OBJ_CHAR_MINUS || *p == MESH_OBJ_CHAR_PLUS)) {
            if (*p == MESH_OBJ_CHAR_MINUS) { direction = MESH_OBJ_I32_NEG_ONE; }
            p++;
        }
        if (p == end || !is_digit(*p)) { return false; }
        while (p < end && is_digit(*p)) {
            if (exponent > MESH_OBJ_EXPONENT_LIMIT) { return false; }
            exponent = exponent * MESH_OBJ_I32_TEN + (int32_t)(*p++ - MESH_OBJ_CHAR_DIGIT_0);
        }
        value *= pow(MESH_OBJ_DOUBLE_TEN, (double)(direction * exponent));
    }
    if (p < end && !is_whitespace(*p) && *p != MESH_OBJ_CHAR_HASH) { return false; }
    value *= (double)sign;
    if (!isfinite(value) || fabs(value) > (double)FLT_MAX) { return false; }
    *out = (float)value;
    *cursor = p;
    return true;
}

static bool parse_face_index(const char **cursor, const char *end, uint32_t vertex_count, uint32_t *out)
{
    const char *p = skip_whitespace(*cursor, end);
    bool negative = p < end && *p == MESH_OBJ_CHAR_MINUS;
    if (negative || (p < end && *p == MESH_OBJ_CHAR_PLUS)) { p++; }
    if (p == end || !is_digit(*p)) { return false; }
    uint32_t value = MESH_OBJ_U32_ZERO;
    while (p < end && is_digit(*p)) {
        uint32_t digit = (uint32_t)(*p++ - MESH_OBJ_CHAR_DIGIT_0);
        if (value > (UINT32_MAX - digit) / MESH_OBJ_U32_TEN) { return false; }
        value = value * MESH_OBJ_U32_TEN + digit;
    }
    if (value == MESH_OBJ_U32_ZERO || value > vertex_count) { return false; }
    *out = negative ? vertex_count - value : value - MESH_OBJ_U32_ONE;
    if (p < end && *p == MESH_OBJ_CHAR_SLASH) {
        while (p < end && !is_whitespace(*p) && *p != MESH_OBJ_CHAR_HASH) {
            if (*p != MESH_OBJ_CHAR_SLASH && *p != MESH_OBJ_CHAR_MINUS && !is_digit(*p)) { return false; }
            p++;
        }
    }
    if (p < end && !is_whitespace(*p) && *p != MESH_OBJ_CHAR_HASH) { return false; }
    *cursor = p;
    return true;
}

static EngineResult parse_lines(const char *bytes, const char *end, AssetMesh3D *mesh, MeshObjParseResult *result)
{
    *result = (MeshObjParseResult)MESH_OBJ_PARSE_EMPTY;
    result->bounds.min = (Vec3){FLT_MAX, FLT_MAX, FLT_MAX};
    result->bounds.max = (Vec3){-FLT_MAX, -FLT_MAX, -FLT_MAX};
    while (bytes < end) {
        const char *line_end = bytes;
        while (line_end < end && *line_end != MESH_OBJ_CHAR_NEWLINE) { line_end++; }
        const char *p = skip_whitespace(bytes, line_end);
        if (p < line_end && line_end - p > (ptrdiff_t)MESH_OBJ_SIZE_ONE && is_whitespace(p[MESH_OBJ_SIZE_ONE])) {
            char kind = *p++;
            if (kind == MESH_OBJ_CHAR_V) {
                if (result->vertex_count == UINT32_MAX) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                if (mesh != NULL) {
                    if (result->vertex_count >= mesh->vertex_count) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                    Vertex3D *vertex = &mesh->vertices[result->vertex_count];
                    if (!parse_float(&p, line_end, &vertex->position.x) ||
                        !parse_float(&p, line_end, &vertex->position.y) ||
                        !parse_float(&p, line_end, &vertex->position.z)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                    vertex->normal.y = MESH_OBJ_FLOAT_ONE;
                    vertex->tangent.x = MESH_OBJ_FLOAT_ONE;
                    vertex->tangent.w = MESH_OBJ_FLOAT_ONE;
                    Vec3 v = vertex->position;
                    result->bounds.min.x = fminf(result->bounds.min.x, v.x);
                    result->bounds.min.y = fminf(result->bounds.min.y, v.y);
                    result->bounds.min.z = fminf(result->bounds.min.z, v.z);
                    result->bounds.max.x = fmaxf(result->bounds.max.x, v.x);
                    result->bounds.max.y = fmaxf(result->bounds.max.y, v.y);
                    result->bounds.max.z = fmaxf(result->bounds.max.z, v.z);
                }
                result->vertex_count++;
            } else if (kind == MESH_OBJ_CHAR_F) {
                uint32_t corners = MESH_OBJ_U32_ZERO;
                uint32_t first = MESH_OBJ_U32_ZERO;
                uint32_t previous = MESH_OBJ_U32_ZERO;
                p = skip_whitespace(p, line_end);
                while (p < line_end && *p != MESH_OBJ_CHAR_HASH) {
                    uint32_t current = MESH_OBJ_U32_ZERO;
                    if (mesh != NULL) {
                        if (!parse_face_index(&p, line_end, result->vertex_count, &current)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                    } else {
                        while (p < line_end && !is_whitespace(*p) && *p != MESH_OBJ_CHAR_HASH) { p++; }
                    }
                    if (corners >= MESH_OBJ_U32_TWO) {
                        if (result->index_count > UINT32_MAX - MESH_OBJ_U32_THREE) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                        if (mesh != NULL) {
                            if (mesh->index_count - result->index_count < MESH_OBJ_U32_THREE) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                            mesh->indices[result->index_count] = first;
                            mesh->indices[result->index_count + MESH_OBJ_U32_ONE] = previous;
                            mesh->indices[result->index_count + MESH_OBJ_U32_TWO] = current;
                        }
                        result->index_count += MESH_OBJ_U32_THREE;
                    }
                    if (corners == MESH_OBJ_U32_ZERO) { first = current; }
                    previous = current;
                    if (corners == UINT32_MAX) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
                    corners++;
                    p = skip_whitespace(p, line_end);
                }
                if (corners < MESH_OBJ_U32_THREE) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
            }
        }
        bytes = line_end < end ? line_end + MESH_OBJ_SIZE_ONE : end;
    }
    return result->vertex_count != MESH_OBJ_U32_ZERO && result->index_count != MESH_OBJ_U32_ZERO ?
        ENGINE_RESULT_OK : ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
}

EngineResult mesh_obj_load_from_bytes(Allocator *allocator, const uint8_t *bytes, size_t byte_count, AssetMesh3D **out_mesh)
{
    if (out_mesh != NULL) { *out_mesh = NULL; }
    if (allocator == NULL || bytes == NULL || out_mesh == NULL || byte_count == MESH_OBJ_SIZE_ZERO ||
        byte_count > (size_t)PTRDIFF_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const char *begin = (const char *)bytes;
    const char *end = begin + byte_count;
    MeshObjParseResult counts = {0};
    EngineResult status = parse_lines(begin, end, NULL, &counts);
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t allocation_bytes = SIZE_ZERO;
    status = memory_multiply_size_checked(counts.vertex_count, sizeof(Vertex3D), &allocation_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(counts.index_count, sizeof(uint32_t), &allocation_bytes);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    AssetMesh3D *mesh = NULL;
    status = allocator_alloc_zeroed(allocator, sizeof(*mesh), _Alignof(AssetMesh3D), (void **)&mesh);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = mesh_3d_init(mesh, allocator, counts.vertex_count, counts.index_count);
    if (status == ENGINE_RESULT_OK) { status = parse_lines(begin, end, mesh, &counts); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(mesh_obj_free(allocator, mesh));
        return status;
    }
    mesh->submesh_count = MESH_OBJ_U32_ONE;
    mesh->submeshes[MESH_OBJ_U32_ZERO].index_count = counts.index_count;
    mesh->submeshes[MESH_OBJ_U32_ZERO].local_bounds = counts.bounds;
    mesh->total_bounds = counts.bounds;
    *out_mesh = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult mesh_obj_free(Allocator *allocator, AssetMesh3D *mesh)
{
    if (allocator == NULL || mesh == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    engine_result_ignore(mesh_3d_cleanup(mesh));
    return allocator_free(allocator, mesh, sizeof(AssetMesh3D));
}
