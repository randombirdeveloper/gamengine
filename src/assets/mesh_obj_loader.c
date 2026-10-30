#include "assets/mesh_obj_loader.h"
#include <string.h>
#include "assets/mesh_3d_defs.h"
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static bool is_whitespace(char c)
{
    return c == MESH_OBJ_CHAR_SPACE || c == MESH_OBJ_CHAR_TAB ||
           c == MESH_OBJ_CHAR_CR || c == MESH_OBJ_CHAR_NEWLINE;
}

static const char *skip_whitespace(const char *p, const char *end)
{
    while (p < end && is_whitespace(*p)) {
        p++;
    }
    return p;
}

static const char *parse_float(const char *p, const char *end, float *out_val)
{
    p = skip_whitespace(p, end);
    if (p >= end) return p;

    float sign = MESH_OBJ_FLOAT_ONE;
    if (*p == MESH_OBJ_CHAR_MINUS) {
        sign = -MESH_OBJ_FLOAT_ONE;
        p++;
    }

    float int_part = MESH_OBJ_FLOAT_ZERO;
    while (p < end && *p >= MESH_OBJ_CHAR_DIGIT_0 && *p <= MESH_OBJ_CHAR_DIGIT_9) {
        int_part = int_part * MESH_OBJ_FLOAT_TEN + (float)(*p - MESH_OBJ_CHAR_DIGIT_0);
        p++;
    }

    float frac_part = MESH_OBJ_FLOAT_ZERO;
    float div = MESH_OBJ_FLOAT_ONE;
    if (p < end && *p == MESH_OBJ_CHAR_DOT) {
        p++;
        while (p < end && *p >= MESH_OBJ_CHAR_DIGIT_0 && *p <= MESH_OBJ_CHAR_DIGIT_9) {
            frac_part = frac_part * MESH_OBJ_FLOAT_TEN + (float)(*p - MESH_OBJ_CHAR_DIGIT_0);
            div *= MESH_OBJ_FLOAT_TEN;
            p++;
        }
    }

    *out_val = sign * (int_part + (frac_part / div));
    return p;
}

static const char *parse_int(const char *p, const char *end, int32_t *out_val)
{
    p = skip_whitespace(p, end);
    if (p >= end) return p;

    int32_t sign = MESH_OBJ_I32_ONE;
    if (*p == MESH_OBJ_CHAR_MINUS) {
        sign = MESH_OBJ_I32_NEG_ONE;
        p++;
    }

    int32_t val = MESH_OBJ_I32_ZERO;
    while (p < end && *p >= MESH_OBJ_CHAR_DIGIT_0 && *p <= MESH_OBJ_CHAR_DIGIT_9) {
        val = val * MESH_OBJ_I32_TEN + (int32_t)(*p - MESH_OBJ_CHAR_DIGIT_0);
        p++;
    }

    *out_val = sign * val;
    return p;
}

static const char *parse_face_index(const char *p, const char *end, uint32_t *out_idx)
{
    int32_t raw_idx = MESH_OBJ_I32_ZERO;
    p = parse_int(p, end, &raw_idx);
    if (raw_idx > MESH_OBJ_I32_ZERO) {
        *out_idx = (uint32_t)(raw_idx - MESH_OBJ_I32_ONE);
    } else {
        *out_idx = MESH_OBJ_U32_ZERO;
    }

    if (p < end && *p == MESH_OBJ_CHAR_SLASH) {
        p++;
        if (p < end && *p != MESH_OBJ_CHAR_SLASH) {
            int32_t dummy = MESH_OBJ_I32_ZERO;
            p = parse_int(p, end, &dummy);
        }
        if (p < end && *p == MESH_OBJ_CHAR_SLASH) {
            p++;
            int32_t dummy = MESH_OBJ_I32_ZERO;
            p = parse_int(p, end, &dummy);
        }
    }
    return p;
}

ENGINE_NODISCARD EngineResult mesh_obj_load_from_bytes(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    AssetMesh3D **out_mesh)
{
    if (allocator == NULL || bytes == NULL || out_mesh == NULL || byte_count == MESH_OBJ_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    const char *p = (const char *)bytes;
    const char *end = p + byte_count;

    uint32_t v_capacity = MESH_OBJ_MAX_VERTICES;
    uint32_t i_capacity = MESH_OBJ_MAX_INDICES;

    Vertex3D *temp_vertices = NULL;
    uint32_t *temp_indices = NULL;

    EngineResult res = allocator_alloc(allocator, v_capacity * sizeof(Vertex3D), _Alignof(Vertex3D), (void **)&temp_vertices);
    if (res != ENGINE_RESULT_OK) return res;

    res = allocator_alloc(allocator, i_capacity * sizeof(uint32_t), _Alignof(uint32_t), (void **)&temp_indices);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, temp_vertices, v_capacity * sizeof(Vertex3D)));
        return res;
    }

    uint32_t v_count = MESH_OBJ_U32_ZERO;
    uint32_t i_count = MESH_OBJ_U32_ZERO;
    Vec3 bounds_min = { MESH_OBJ_FLOAT_LARGE, MESH_OBJ_FLOAT_LARGE, MESH_OBJ_FLOAT_LARGE };
    Vec3 bounds_max = { MESH_OBJ_FLOAT_NEG_LARGE, MESH_OBJ_FLOAT_NEG_LARGE, MESH_OBJ_FLOAT_NEG_LARGE };

    while (p < end) {
        p = skip_whitespace(p, end);
        if (p >= end) break;

        if (*p == MESH_OBJ_CHAR_HASH) {
            while (p < end && *p != MESH_OBJ_CHAR_NEWLINE) p++;
            continue;
        }

        if (*p == MESH_OBJ_CHAR_V && (p + MESH_OBJ_SIZE_ONE < end) && is_whitespace(*(p + MESH_OBJ_SIZE_ONE))) {
            p += MESH_OBJ_U32_TWO;
            float x = MESH_OBJ_FLOAT_ZERO;
            float y = MESH_OBJ_FLOAT_ZERO;
            float z = MESH_OBJ_FLOAT_ZERO;
            p = parse_float(p, end, &x);
            p = parse_float(p, end, &y);
            p = parse_float(p, end, &z);

            if (v_count < v_capacity) {
                temp_vertices[v_count].position = (Vec3){ x, y, z };
                temp_vertices[v_count].normal = (Vec3){ MESH_OBJ_FLOAT_ZERO, MESH_OBJ_FLOAT_ONE, MESH_OBJ_FLOAT_ZERO };
                temp_vertices[v_count].tangent = (Vec4){ MESH_OBJ_FLOAT_ONE, MESH_OBJ_FLOAT_ZERO, MESH_OBJ_FLOAT_ZERO, MESH_OBJ_FLOAT_ONE };
                temp_vertices[v_count].uv0 = (Vec2){ MESH_OBJ_FLOAT_ZERO, MESH_OBJ_FLOAT_ZERO };

                if (x < bounds_min.x) bounds_min.x = x;
                if (y < bounds_min.y) bounds_min.y = y;
                if (z < bounds_min.z) bounds_min.z = z;

                if (x > bounds_max.x) bounds_max.x = x;
                if (y > bounds_max.y) bounds_max.y = y;
                if (z > bounds_max.z) bounds_max.z = z;

                v_count++;
            }
        } else if (*p == MESH_OBJ_CHAR_F && (p + MESH_OBJ_SIZE_ONE < end) && is_whitespace(*(p + MESH_OBJ_SIZE_ONE))) {
            p += MESH_OBJ_U32_TWO;
            uint32_t idx0 = MESH_OBJ_U32_ZERO;
            uint32_t idx1 = MESH_OBJ_U32_ZERO;
            uint32_t idx2 = MESH_OBJ_U32_ZERO;
            p = parse_face_index(p, end, &idx0);
            p = parse_face_index(p, end, &idx1);
            p = parse_face_index(p, end, &idx2);

            if (i_count + MESH_OBJ_U32_THREE <= i_capacity) {
                temp_indices[i_count++] = idx0;
                temp_indices[i_count++] = idx1;
                temp_indices[i_count++] = idx2;
            }

            p = skip_whitespace(p, end);
            if (p < end && *p != MESH_OBJ_CHAR_NEWLINE && *p != MESH_OBJ_CHAR_CR && *p != MESH_OBJ_CHAR_HASH) {
                uint32_t idx3 = MESH_OBJ_U32_ZERO;
                p = parse_face_index(p, end, &idx3);
                if (i_count + MESH_OBJ_U32_THREE <= i_capacity) {
                    temp_indices[i_count++] = idx0;
                    temp_indices[i_count++] = idx2;
                    temp_indices[i_count++] = idx3;
                }
            }
        }

        while (p < end && *p != MESH_OBJ_CHAR_NEWLINE) {
            p++;
        }
    }

    if (v_count == MESH_OBJ_U32_ZERO || i_count == MESH_OBJ_U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, temp_indices, i_capacity * sizeof(uint32_t)));
        engine_result_ignore(allocator_free(allocator, temp_vertices, v_capacity * sizeof(Vertex3D)));
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    AssetMesh3D *mesh = NULL;
    res = allocator_alloc(allocator, sizeof(AssetMesh3D), _Alignof(AssetMesh3D), (void **)&mesh);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, temp_indices, i_capacity * sizeof(uint32_t)));
        engine_result_ignore(allocator_free(allocator, temp_vertices, v_capacity * sizeof(Vertex3D)));
        return res;
    }

    res = mesh_3d_init(mesh, allocator, v_count, i_count);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, mesh, sizeof(AssetMesh3D)));
        engine_result_ignore(allocator_free(allocator, temp_indices, i_capacity * sizeof(uint32_t)));
        engine_result_ignore(allocator_free(allocator, temp_vertices, v_capacity * sizeof(Vertex3D)));
        return res;
    }

    memcpy(mesh->vertices, temp_vertices, v_count * sizeof(Vertex3D));
    memcpy(mesh->indices, temp_indices, i_count * sizeof(uint32_t));

    mesh->submesh_count = MESH_OBJ_U32_ONE;
    mesh->submeshes[MESH_OBJ_U32_ZERO].first_index = MESH_OBJ_U32_ZERO;
    mesh->submeshes[MESH_OBJ_U32_ZERO].index_count = i_count;
    mesh->submeshes[MESH_OBJ_U32_ZERO].material_slot = MESH_OBJ_U32_ZERO;
    mesh->submeshes[MESH_OBJ_U32_ZERO].local_bounds.min = bounds_min;
    mesh->submeshes[MESH_OBJ_U32_ZERO].local_bounds.max = bounds_max;
    mesh->total_bounds.min = bounds_min;
    mesh->total_bounds.max = bounds_max;

    engine_result_ignore(allocator_free(allocator, temp_indices, i_capacity * sizeof(uint32_t)));
    engine_result_ignore(allocator_free(allocator, temp_vertices, v_capacity * sizeof(Vertex3D)));

    *out_mesh = mesh;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult mesh_obj_free(
    Allocator *allocator,
    AssetMesh3D *mesh)
{
    if (allocator == NULL || mesh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(mesh_3d_cleanup(mesh));
    return allocator_free(allocator, mesh, sizeof(AssetMesh3D));
}
