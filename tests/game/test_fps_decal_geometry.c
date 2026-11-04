#include "game/test_fps_decal_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_decal_geometry.h"
#include "game/fps_defs.h"
#include "game/test_fps_decal_geometry_defs.h"
#include "math/quat.h"

static AABB3 make_test_bounds(void)
{
    return aabb3_create(
        vec3_create(TEST_DECAL_BOUNDS_MIN_X, TEST_DECAL_BOUNDS_MIN_Y, TEST_DECAL_BOUNDS_MIN_Z),
        vec3_create(TEST_DECAL_BOUNDS_MAX_X, TEST_DECAL_BOUNDS_MAX_Y, TEST_DECAL_BOUNDS_MAX_Z));
}

static void test_center_in_bounds(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(FPS_F32_ONE, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_TRUE(ctx, ok);
    TEST_CHECK_FLOAT_NEAR(ctx, size, TEST_DECAL_START_SIZE, MATH_EPSILON_F32);
}

static void test_outside_face_bounds(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_BOUNDS_MAX_X + FPS_F32_ONE, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_FALSE(ctx, ok);
    FpsDecalClippedPolygon poly = {0};
    Vec3 t_half = vec3_create(TEST_DECAL_HALF_SIZE, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 b_half = vec3_create(FPS_F32_ZERO, TEST_DECAL_HALF_SIZE, FPS_F32_ZERO);
    TEST_CHECK_FALSE(ctx, fps_decal_clip_polygon_to_bounds(bounds, pos, norm, t_half, b_half, &poly));
}

static void test_clipping_near_edge(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_NEAR_EDGE_X, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_TRUE(ctx, ok);
    TEST_CHECK_FLOAT_NEAR(ctx, size, TEST_DECAL_EXPECTED_CLIPPED_SIZE, MATH_EPSILON_F32);
}

static void test_too_close_rejected(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_TOO_CLOSE_X, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_FALSE(ctx, ok);
}

static void test_nonuniform_scale_normal(TestCaseContext *ctx)
{
    Mat4 scale = mat4_from_scale(vec3_create(TEST_DECAL_SCALE_X, TEST_DECAL_SCALE_Y, TEST_DECAL_SCALE_Z));
    Vec3 local_norm = vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ZERO));
    Vec3 world_norm = fps_decal_transform_normal_local_to_world(scale, local_norm);
    Vec3 local_tangent = vec3_normalize(vec3_create(FPS_F32_ONE, -FPS_F32_ONE, FPS_F32_ZERO));
    Vec3 world_tangent = vec3_normalize(mat4_transform_vec3_dir(scale, local_tangent));
    float dot_prod = vec3_dot(world_norm, world_tangent);
    TEST_CHECK_FLOAT_NEAR(ctx, dot_prod, FPS_F32_ZERO, MATH_EPSILON_F32);
    Vec3 back_local = fps_decal_transform_normal_world_to_local(scale, world_norm);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(back_local, local_tangent), FPS_F32_ZERO, MATH_EPSILON_F32);
}

static void test_tangent_orthonormality(TestCaseContext *ctx)
{
    Vec3 normals[] = {
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE),
        vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO),
        vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO),
        vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE))
    };
    for (size_t i = SIZE_ZERO; i < sizeof(normals) / sizeof(normals[INDEX_FIRST]); i += SIZE_ONE) {
        Vec3 t = {0};
        Vec3 b = {0};
        fps_decal_build_tangent_frame(normals[i], &t, &b);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(t, normals[i]), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(b, normals[i]), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(t, b), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(t), FPS_F32_ONE, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(b), FPS_F32_ONE, MATH_EPSILON_F32);
    }
}

static void test_polygon_clip_door_gap_preserves_uv_scale(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_NEAR_EDGE_X, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    Vec3 t_half = vec3_create(TEST_DECAL_HALF_SIZE, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 b_half = vec3_create(FPS_F32_ZERO, TEST_DECAL_HALF_SIZE, FPS_F32_ZERO);
    FpsDecalClippedPolygon poly = {0};
    TEST_CHECK_TRUE(ctx, fps_decal_clip_polygon_to_bounds(bounds, pos, norm, t_half, b_half, &poly));
    TEST_CHECK_U32_EQ(ctx, poly.vertex_count, FPS_DECAL_QUAD_VERTS);
    float min_x = poly.vertices[INDEX_FIRST].x, max_x = poly.vertices[INDEX_FIRST].x;
    float min_y = poly.vertices[INDEX_FIRST].y, max_y = poly.vertices[INDEX_FIRST].y;
    float min_u = poly.uvs[INDEX_FIRST].x, max_u = poly.uvs[INDEX_FIRST].x;
    float min_v = poly.uvs[INDEX_FIRST].y, max_v = poly.uvs[INDEX_FIRST].y;
    for (uint32_t i = U32_ZERO; i < poly.vertex_count; i += U32_ONE) {
        if (poly.vertices[i].x < min_x) { min_x = poly.vertices[i].x; }
        if (poly.vertices[i].x > max_x) { max_x = poly.vertices[i].x; }
        if (poly.vertices[i].y < min_y) { min_y = poly.vertices[i].y; }
        if (poly.vertices[i].y > max_y) { max_y = poly.vertices[i].y; }
        if (poly.uvs[i].x < min_u) { min_u = poly.uvs[i].x; }
        if (poly.uvs[i].x > max_u) { max_u = poly.uvs[i].x; }
        if (poly.uvs[i].y < min_v) { min_v = poly.uvs[i].y; }
        if (poly.uvs[i].y > max_v) { max_v = poly.uvs[i].y; }
    }
    TEST_CHECK_FLOAT_NEAR(ctx, min_x, TEST_DECAL_BOUNDS_MIN_X, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, max_x, TEST_DECAL_EXPECTED_MAX_X, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, max_y - min_y, TEST_DECAL_START_SIZE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, min_u, TEST_DECAL_EXPECTED_MIN_U, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, max_u, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, min_v, FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, max_v, FPS_F32_ONE, MATH_EPSILON_F32);
}

static void test_polygon_clip_corner_and_fridge_shelf(TestCaseContext *ctx)
{
    AABB3 fridge_body = aabb3_create(
        vec3_create(TEST_DECAL_FRIDGE_MIN_X, TEST_DECAL_FRIDGE_MIN_Y, TEST_DECAL_FRIDGE_MIN_Z),
        vec3_create(TEST_DECAL_FRIDGE_MAX_X, TEST_DECAL_FRIDGE_MAX_Y, TEST_DECAL_FRIDGE_MAX_Z));
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    Vec3 t_half = vec3_create(TEST_DECAL_HALF_SIZE, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 b_half = vec3_create(FPS_F32_ZERO, TEST_DECAL_HALF_SIZE, FPS_F32_ZERO);
    Vec3 bay_hit = vec3_create( TEST_DECAL_FRIDGE_INNER_X - TEST_DECAL_NEAR_EDGE_X,
        TEST_DECAL_FRIDGE_HIT_BAY_Y, TEST_DECAL_FRIDGE_MAX_Z);
    AABB3 bay_sub = fps_decal_resolve_fridge_subbounds(fridge_body, bay_hit, norm);
    FpsDecalClippedPolygon bay_poly = {0};
    TEST_CHECK_TRUE(ctx, fps_decal_clip_polygon_to_bounds(bay_sub, bay_hit, norm, t_half, b_half, &bay_poly));
    TEST_CHECK_U32_EQ(ctx, bay_poly.vertex_count, FPS_DECAL_QUAD_VERTS);
    for (uint32_t i = U32_ZERO; i < bay_poly.vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, bay_poly.vertices[i].x <= TEST_DECAL_FRIDGE_INNER_X + MATH_EPSILON_F32);
        TEST_CHECK_TRUE(ctx, bay_poly.vertices[i].y <= TEST_DECAL_FRIDGE_SHELF2_MIN_Y + MATH_EPSILON_F32);
    }
    Vec3 shelf_hit = vec3_create(FPS_F32_ZERO, TEST_DECAL_FRIDGE_HIT_SHELF_Y, TEST_DECAL_FRIDGE_MAX_Z);
    AABB3 shelf_sub = fps_decal_resolve_fridge_subbounds(fridge_body, shelf_hit, norm);
    FpsDecalClippedPolygon shelf_poly = {0};
    TEST_CHECK_TRUE(ctx, fps_decal_clip_polygon_to_bounds(shelf_sub, shelf_hit, norm, t_half, b_half, &shelf_poly));
    for (uint32_t i = U32_ZERO; i < shelf_poly.vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, shelf_poly.vertices[i].y >= TEST_DECAL_FRIDGE_SHELF2_MIN_Y - MATH_EPSILON_F32);
        TEST_CHECK_TRUE(ctx, shelf_poly.vertices[i].y <= TEST_DECAL_FRIDGE_SHELF2_MAX_Y + MATH_EPSILON_F32);
    }
}

static void test_polygon_clip_triangle_mesh_edge(TestCaseContext *ctx)
{
    Vec3 v0 = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 v1 = vec3_create(TEST_DECAL_TRI_SIZE, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 v2 = vec3_create(FPS_F32_ZERO, TEST_DECAL_TRI_SIZE, FPS_F32_ZERO);
    Vec3 v3 = vec3_create(TEST_DECAL_TRI_SIZE, TEST_DECAL_TRI_SIZE, FPS_F32_ZERO);
    Vec3 hit = vec3_create(TEST_DECAL_TRI_HIT_X, TEST_DECAL_TRI_HIT_Y, FPS_F32_ZERO);
    Vec3 t_half = vec3_create(TEST_DECAL_HALF_SIZE, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 b_half = vec3_create(FPS_F32_ZERO, TEST_DECAL_HALF_SIZE, FPS_F32_ZERO);
    FpsDecalClippedPolygon poly0 = {0}, poly1 = {0};
    TEST_CHECK_TRUE(ctx, fps_decal_clip_polygon_to_triangle(v0, v1, v2, hit, t_half, b_half, &poly0));
    TEST_CHECK_TRUE(ctx, fps_decal_clip_polygon_to_triangle(v2, v1, v3, hit, t_half, b_half, &poly1));
    TEST_CHECK_TRUE(ctx, poly0.vertex_count >= FPS_DECAL_MIN_CLIP_VERTS);
    TEST_CHECK_TRUE(ctx, poly1.vertex_count >= FPS_DECAL_MIN_CLIP_VERTS);
    for (uint32_t i = U32_ZERO; i < poly0.vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, poly0.vertices[i].x + poly0.vertices[i].y <= TEST_DECAL_TRI_SIZE + MATH_EPSILON_F32);
        TEST_CHECK_TRUE(ctx, poly0.uvs[i].x >= -MATH_EPSILON_F32 && poly0.uvs[i].x <= FPS_F32_ONE + MATH_EPSILON_F32);
    }
    for (uint32_t i = U32_ZERO; i < poly1.vertex_count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, poly1.vertices[i].x + poly1.vertices[i].y >= TEST_DECAL_TRI_SIZE - MATH_EPSILON_F32);
    }
}

static void test_polygon_transform_rotation_and_nonuniform_scale(TestCaseContext *ctx)
{
    Quat rot = quat_from_axis_angle(
        vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE)), TEST_DECAL_ROT_ANGLE_RAD);
    Mat4 trs = mat4_from_trs(
        vec3_create(TEST_DECAL_TRS_OFFSET_X, TEST_DECAL_TRS_OFFSET_Y, TEST_DECAL_TRS_OFFSET_Z),
        rot,
        vec3_create(TEST_DECAL_SCALE_X, TEST_DECAL_SCALE_Y, TEST_DECAL_SCALE_Z));
    Vec3 local_n = vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 local_t = {0}, local_b = {0};
    fps_decal_build_tangent_frame(local_n, &local_t, &local_b);
    Vec3 world_n = {0}, world_t = {0}, world_b = {0};
    fps_decal_transform_frame_to_world(trs, local_n, local_t, &world_n, &world_t, &world_b);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(world_n), FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(world_t), FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(world_b), FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(world_n, world_t), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(world_n, world_b), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(world_t, world_b), FPS_F32_ZERO, MATH_EPSILON_F32);
    FpsDecalClippedPolygon poly = {0};
    fps_decal_build_unclipped_quad(
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO),
        vec3_scale(local_t, TEST_DECAL_HALF_SIZE),
        vec3_scale(local_b, TEST_DECAL_HALF_SIZE), &poly);
    Vec3 world_verts[FPS_DECAL_MAX_CLIP_VERTS] = {0};
    fps_decal_transform_polygon_to_world(trs, poly.vertices, poly.vertex_count, world_verts);
    for (uint32_t i = U32_ZERO; i < poly.vertex_count; i += U32_ONE) {
        Vec3 expected = mat4_transform_vec3(trs, poly.vertices[i]);
        TEST_CHECK_FLOAT_NEAR(ctx, world_verts[i].x, expected.x, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, world_verts[i].y, expected.y, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, world_verts[i].z, expected.z, MATH_EPSILON_F32);
    }
}

void test_fps_decal_geometry_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_DECAL_GEOM_CASE_CENTER, test_center_in_bounds},
        {TEST_FPS_DECAL_GEOM_CASE_OUTSIDE, test_outside_face_bounds},
        {TEST_FPS_DECAL_GEOM_CASE_CLIPPING, test_clipping_near_edge},
        {TEST_FPS_DECAL_GEOM_CASE_TOO_CLOSE, test_too_close_rejected},
        {TEST_FPS_DECAL_GEOM_CASE_NONUNIFORM, test_nonuniform_scale_normal},
        {TEST_FPS_DECAL_GEOM_CASE_TANGENT, test_tangent_orthonormality},
        {TEST_FPS_DECAL_GEOM_CASE_POLY_GAP, test_polygon_clip_door_gap_preserves_uv_scale},
        {TEST_FPS_DECAL_GEOM_CASE_POLY_SHELF, test_polygon_clip_corner_and_fridge_shelf},
        {TEST_FPS_DECAL_GEOM_CASE_POLY_TRI, test_polygon_clip_triangle_mesh_edge},
        {TEST_FPS_DECAL_GEOM_CASE_POLY_TRS, test_polygon_transform_rotation_and_nonuniform_scale}
    };
    TestSuiteDesc suite = {TEST_FPS_DECAL_GEOM_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
