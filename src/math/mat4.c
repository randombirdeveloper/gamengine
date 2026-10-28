#include "math/mat4.h"
#include "math/vec3.h"
#include "core/core_defs.h"
#include <math.h>

Mat4 mat4_identity(void)
{
    Mat4 m = {0};
    m.m[MAT4_IDX_0] = MATH_ONE_F32;
    m.m[MAT4_IDX_5] = MATH_ONE_F32;
    m.m[MAT4_IDX_10] = MATH_ONE_F32;
    m.m[MAT4_IDX_15] = MATH_ONE_F32;
    return m;
}

Mat4 mat4_zero(void)
{
    Mat4 m = {0};
    return m;
}

Mat4 mat4_from_translation(Vec3 translation)
{
    Mat4 m = mat4_identity();
    m.m[MAT4_IDX_12] = translation.x;
    m.m[MAT4_IDX_13] = translation.y;
    m.m[MAT4_IDX_14] = translation.z;
    return m;
}

Mat4 mat4_from_scale(Vec3 scale)
{
    Mat4 m = {0};
    m.m[MAT4_IDX_0] = scale.x;
    m.m[MAT4_IDX_5] = scale.y;
    m.m[MAT4_IDX_10] = scale.z;
    m.m[MAT4_IDX_15] = MATH_ONE_F32;
    return m;
}

Mat4 mat4_from_quat(Quat q)
{
    float xx = q.x * q.x;
    float yy = q.y * q.y;
    float zz = q.z * q.z;
    float xy = q.x * q.y;
    float xz = q.x * q.z;
    float yz = q.y * q.z;
    float wx = q.w * q.x;
    float wy = q.w * q.y;
    float wz = q.w * q.z;

    Mat4 m = {0};
    m.m[MAT4_IDX_0] = MATH_ONE_F32 - MATH_TWO_F32 * (yy + zz);
    m.m[MAT4_IDX_1] = MATH_TWO_F32 * (xy + wz);
    m.m[MAT4_IDX_2] = MATH_TWO_F32 * (xz - wy);

    m.m[MAT4_IDX_4] = MATH_TWO_F32 * (xy - wz);
    m.m[MAT4_IDX_5] = MATH_ONE_F32 - MATH_TWO_F32 * (xx + zz);
    m.m[MAT4_IDX_6] = MATH_TWO_F32 * (yz + wx);

    m.m[MAT4_IDX_8] = MATH_TWO_F32 * (xz + wy);
    m.m[MAT4_IDX_9] = MATH_TWO_F32 * (yz - wx);
    m.m[MAT4_IDX_10] = MATH_ONE_F32 - MATH_TWO_F32 * (xx + yy);

    m.m[MAT4_IDX_15] = MATH_ONE_F32;
    return m;
}

Mat4 mat4_from_trs(Vec3 translation, Quat rotation, Vec3 scale)
{
    Mat4 rot = mat4_from_quat(rotation);

    rot.m[MAT4_IDX_0] *= scale.x;
    rot.m[MAT4_IDX_1] *= scale.x;
    rot.m[MAT4_IDX_2] *= scale.x;

    rot.m[MAT4_IDX_4] *= scale.y;
    rot.m[MAT4_IDX_5] *= scale.y;
    rot.m[MAT4_IDX_6] *= scale.y;

    rot.m[MAT4_IDX_8] *= scale.z;
    rot.m[MAT4_IDX_9] *= scale.z;
    rot.m[MAT4_IDX_10] *= scale.z;

    rot.m[MAT4_IDX_12] = translation.x;
    rot.m[MAT4_IDX_13] = translation.y;
    rot.m[MAT4_IDX_14] = translation.z;

    return rot;
}

Mat4 mat4_mul(Mat4 a, Mat4 b)
{
    Mat4 res = {0};
    for (size_t col = INDEX_FIRST; col < MAT4_COL_COUNT; col += INDEX_STEP) {
        for (size_t row = INDEX_FIRST; row < MAT4_ROW_COUNT; row += INDEX_STEP) {
            float sum = MATH_ZERO_F32;
            for (size_t k = INDEX_FIRST; k < MAT4_ROW_COUNT; k += INDEX_STEP) {
                sum += a.m[k * MAT4_ROW_COUNT + row] * b.m[col * MAT4_ROW_COUNT + k];
            }
            res.m[col * MAT4_ROW_COUNT + row] = sum;
        }
    }
    return res;
}

Vec3 mat4_transform_vec3(Mat4 m, Vec3 v)
{
    float x = m.m[MAT4_IDX_0] * v.x + m.m[MAT4_IDX_4] * v.y + m.m[MAT4_IDX_8] * v.z + m.m[MAT4_IDX_12];
    float y = m.m[MAT4_IDX_1] * v.x + m.m[MAT4_IDX_5] * v.y + m.m[MAT4_IDX_9] * v.z + m.m[MAT4_IDX_13];
    float z = m.m[MAT4_IDX_2] * v.x + m.m[MAT4_IDX_6] * v.y + m.m[MAT4_IDX_10] * v.z + m.m[MAT4_IDX_14];
    float w = m.m[MAT4_IDX_3] * v.x + m.m[MAT4_IDX_7] * v.y + m.m[MAT4_IDX_11] * v.z + m.m[MAT4_IDX_15];

    if (fabsf(w - MATH_ONE_F32) > MATH_EPSILON_F32 && fabsf(w) > MATH_EPSILON_F32) {
        float inv_w = MATH_ONE_F32 / w;
        x *= inv_w;
        y *= inv_w;
        z *= inv_w;
    }

    Vec3 res = {x, y, z};
    return res;
}

Vec3 mat4_transform_vec3_dir(Mat4 m, Vec3 v)
{
    float x = m.m[MAT4_IDX_0] * v.x + m.m[MAT4_IDX_4] * v.y + m.m[MAT4_IDX_8] * v.z;
    float y = m.m[MAT4_IDX_1] * v.x + m.m[MAT4_IDX_5] * v.y + m.m[MAT4_IDX_9] * v.z;
    float z = m.m[MAT4_IDX_2] * v.x + m.m[MAT4_IDX_6] * v.y + m.m[MAT4_IDX_10] * v.z;
    Vec3 res = {x, y, z};
    return res;
}

Vec4 mat4_transform_vec4(Mat4 m, Vec4 v)
{
    float x = m.m[MAT4_IDX_0] * v.x + m.m[MAT4_IDX_4] * v.y + m.m[MAT4_IDX_8] * v.z + m.m[MAT4_IDX_12] * v.w;
    float y = m.m[MAT4_IDX_1] * v.x + m.m[MAT4_IDX_5] * v.y + m.m[MAT4_IDX_9] * v.z + m.m[MAT4_IDX_13] * v.w;
    float z = m.m[MAT4_IDX_2] * v.x + m.m[MAT4_IDX_6] * v.y + m.m[MAT4_IDX_10] * v.z + m.m[MAT4_IDX_14] * v.w;
    float w = m.m[MAT4_IDX_3] * v.x + m.m[MAT4_IDX_7] * v.y + m.m[MAT4_IDX_11] * v.z + m.m[MAT4_IDX_15] * v.w;
    Vec4 res = {x, y, z, w};
    return res;
}

Mat4 mat4_transpose(Mat4 m)
{
    Mat4 res = {0};
    for (size_t col = INDEX_FIRST; col < MAT4_COL_COUNT; col += INDEX_STEP) {
        for (size_t row = INDEX_FIRST; row < MAT4_ROW_COUNT; row += INDEX_STEP) {
            res.m[row * MAT4_COL_COUNT + col] = m.m[col * MAT4_ROW_COUNT + row];
        }
    }
    return res;
}

float mat4_determinant(Mat4 m)
{
    float s0 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_5] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_1];
    float s1 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_6] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_2];
    float s2 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_3];
    float s3 = m.m[MAT4_IDX_1] * m.m[MAT4_IDX_6] - m.m[MAT4_IDX_5] * m.m[MAT4_IDX_2];
    float s4 = m.m[MAT4_IDX_1] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_5] * m.m[MAT4_IDX_3];
    float s5 = m.m[MAT4_IDX_2] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_6] * m.m[MAT4_IDX_3];

    float c5 = m.m[MAT4_IDX_10] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_14] * m.m[MAT4_IDX_11];
    float c4 = m.m[MAT4_IDX_9] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_13] * m.m[MAT4_IDX_11];
    float c3 = m.m[MAT4_IDX_9] * m.m[MAT4_IDX_14] - m.m[MAT4_IDX_13] * m.m[MAT4_IDX_10];
    float c2 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_11];
    float c1 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_14] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_10];
    float c0 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_13] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_9];

    return s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;
}

bool mat4_inverse(Mat4 m, Mat4 *out_inv)
{
    if (out_inv == NULL) {
        return false;
    }

    float s0 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_5] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_1];
    float s1 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_6] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_2];
    float s2 = m.m[MAT4_IDX_0] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_4] * m.m[MAT4_IDX_3];
    float s3 = m.m[MAT4_IDX_1] * m.m[MAT4_IDX_6] - m.m[MAT4_IDX_5] * m.m[MAT4_IDX_2];
    float s4 = m.m[MAT4_IDX_1] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_5] * m.m[MAT4_IDX_3];
    float s5 = m.m[MAT4_IDX_2] * m.m[MAT4_IDX_7] - m.m[MAT4_IDX_6] * m.m[MAT4_IDX_3];

    float c5 = m.m[MAT4_IDX_10] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_14] * m.m[MAT4_IDX_11];
    float c4 = m.m[MAT4_IDX_9] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_13] * m.m[MAT4_IDX_11];
    float c3 = m.m[MAT4_IDX_9] * m.m[MAT4_IDX_14] - m.m[MAT4_IDX_13] * m.m[MAT4_IDX_10];
    float c2 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_15] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_11];
    float c1 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_14] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_10];
    float c0 = m.m[MAT4_IDX_8] * m.m[MAT4_IDX_13] - m.m[MAT4_IDX_12] * m.m[MAT4_IDX_9];

    float det = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;
    if (fabsf(det) < MATH_EPSILON_F32) {
        return false;
    }

    float inv_det = MATH_ONE_F32 / det;
    out_inv->m[MAT4_IDX_0] = (m.m[MAT4_IDX_5] * c5 - m.m[MAT4_IDX_6] * c4 + m.m[MAT4_IDX_7] * c3) * inv_det;
    out_inv->m[MAT4_IDX_1] = (-m.m[MAT4_IDX_1] * c5 + m.m[MAT4_IDX_2] * c4 - m.m[MAT4_IDX_3] * c3) * inv_det;
    out_inv->m[MAT4_IDX_2] = (m.m[MAT4_IDX_13] * s5 - m.m[MAT4_IDX_14] * s4 + m.m[MAT4_IDX_15] * s3) * inv_det;
    out_inv->m[MAT4_IDX_3] = (-m.m[MAT4_IDX_9] * s5 + m.m[MAT4_IDX_10] * s4 - m.m[MAT4_IDX_11] * s3) * inv_det;

    out_inv->m[MAT4_IDX_4] = (-m.m[MAT4_IDX_4] * c5 + m.m[MAT4_IDX_6] * c2 - m.m[MAT4_IDX_7] * c1) * inv_det;
    out_inv->m[MAT4_IDX_5] = (m.m[MAT4_IDX_0] * c5 - m.m[MAT4_IDX_2] * c2 + m.m[MAT4_IDX_3] * c1) * inv_det;
    out_inv->m[MAT4_IDX_6] = (-m.m[MAT4_IDX_12] * s5 + m.m[MAT4_IDX_14] * s2 - m.m[MAT4_IDX_15] * s1) * inv_det;
    out_inv->m[MAT4_IDX_7] = (m.m[MAT4_IDX_8] * s5 - m.m[MAT4_IDX_10] * s2 + m.m[MAT4_IDX_11] * s1) * inv_det;

    out_inv->m[MAT4_IDX_8] = (m.m[MAT4_IDX_4] * c4 - m.m[MAT4_IDX_5] * c2 + m.m[MAT4_IDX_7] * c0) * inv_det;
    out_inv->m[MAT4_IDX_9] = (-m.m[MAT4_IDX_0] * c4 + m.m[MAT4_IDX_1] * c2 - m.m[MAT4_IDX_3] * c0) * inv_det;
    out_inv->m[MAT4_IDX_10] = (m.m[MAT4_IDX_12] * s4 - m.m[MAT4_IDX_13] * s2 + m.m[MAT4_IDX_15] * s0) * inv_det;
    out_inv->m[MAT4_IDX_11] = (-m.m[MAT4_IDX_8] * s4 + m.m[MAT4_IDX_9] * s2 - m.m[MAT4_IDX_11] * s0) * inv_det;

    out_inv->m[MAT4_IDX_12] = (-m.m[MAT4_IDX_4] * c3 + m.m[MAT4_IDX_5] * c1 - m.m[MAT4_IDX_6] * c0) * inv_det;
    out_inv->m[MAT4_IDX_13] = (m.m[MAT4_IDX_0] * c3 - m.m[MAT4_IDX_1] * c1 + m.m[MAT4_IDX_2] * c0) * inv_det;
    out_inv->m[MAT4_IDX_14] = (-m.m[MAT4_IDX_12] * s3 + m.m[MAT4_IDX_13] * s1 - m.m[MAT4_IDX_14] * s0) * inv_det;
    out_inv->m[MAT4_IDX_15] = (m.m[MAT4_IDX_8] * s3 - m.m[MAT4_IDX_9] * s1 + m.m[MAT4_IDX_10] * s0) * inv_det;

    return true;
}

Mat4 mat4_ortho_rh_zo(float left, float right, float bottom, float top, float near_z, float far_z)
{
    Mat4 m = {0};
    float rml = right - left;
    float tmb = top - bottom;
    float fmn = far_z - near_z;

    m.m[MAT4_IDX_0] = MATH_TWO_F32 / rml;
    m.m[MAT4_IDX_5] = MATH_TWO_F32 / tmb;
    m.m[MAT4_IDX_10] = -MATH_ONE_F32 / fmn;

    m.m[MAT4_IDX_12] = -(right + left) / rml;
    m.m[MAT4_IDX_13] = -(top + bottom) / tmb;
    m.m[MAT4_IDX_14] = -near_z / fmn;
    m.m[MAT4_IDX_15] = MATH_ONE_F32;

    return m;
}

Mat4 mat4_perspective_rh_zo(float fov_y_rad, float aspect_ratio, float near_z, float far_z)
{
    Mat4 m = {0};
    float f = MATH_ONE_F32 / tanf(fov_y_rad * MATH_HALF_F32);
    float nmf = near_z - far_z;

    m.m[MAT4_IDX_0] = f / aspect_ratio;
    m.m[MAT4_IDX_5] = f;
    m.m[MAT4_IDX_10] = far_z / nmf;
    m.m[MAT4_IDX_11] = MATH_NEGATIVE_ONE_F32;
    m.m[MAT4_IDX_14] = (far_z * near_z) / nmf;

    return m;
}

Mat4 mat4_look_at_rh(Vec3 eye, Vec3 target, Vec3 up)
{
    Vec3 f = vec3_normalize(vec3_sub(target, eye));
    Vec3 s = vec3_normalize(vec3_cross(f, up));
    Vec3 u = vec3_cross(s, f);

    Mat4 m = {0};
    m.m[MAT4_IDX_0] = s.x;
    m.m[MAT4_IDX_1] = u.x;
    m.m[MAT4_IDX_2] = -f.x;

    m.m[MAT4_IDX_4] = s.y;
    m.m[MAT4_IDX_5] = u.y;
    m.m[MAT4_IDX_6] = -f.y;

    m.m[MAT4_IDX_8] = s.z;
    m.m[MAT4_IDX_9] = u.z;
    m.m[MAT4_IDX_10] = -f.z;

    m.m[MAT4_IDX_12] = -vec3_dot(s, eye);
    m.m[MAT4_IDX_13] = -vec3_dot(u, eye);
    m.m[MAT4_IDX_14] = vec3_dot(f, eye);
    m.m[MAT4_IDX_15] = MATH_ONE_F32;

    return m;
}
