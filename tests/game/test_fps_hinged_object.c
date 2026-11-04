#include "game/test_fps_hinged_object.h"
#include "game/test_fps_hinged_object_defs.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_impact_pool.h"
#include "game/fps_monster_navigation.h"
#include "game/fps_surface_query.h"
#include "memory/tracking_allocator.h"

static void test_hinge_angles_and_directions(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    FpsHospitalDoor *door = &hospital.doors[FPS_U32_ZERO];

    FpsSurfaceHit hit = {0};
    Ray3 center_ray = ray3_create(
        vec3_create(FPS_F32_ZERO, TEST_HINGE_EYE_Y, TEST_HINGE_RAY_ORIGIN_Z),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, center_ray, TEST_HINGE_RAY_MAX, &hit));
    TEST_CHECK_TRUE(context, hit.hit);
    TEST_CHECK_U32_EQ(context, hit.surface.kind, (uint32_t)FPS_SURFACE_DOOR);
    float closed_dist = hit.distance;

    door->has_hinge_state = true;
    door->has_explicit_angle = true;
    door->current_angle_deg = TEST_HINGE_HALF_ANGLE_DEG;
    door->target_angle_deg = TEST_HINGE_HALF_ANGLE_DEG;

    Ray3 gap_ray = ray3_create(
        vec3_create(TEST_HINGE_OPEN_GAP_X, TEST_HINGE_EYE_Y, TEST_HINGE_RAY_ORIGIN_Z),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    FpsSurfaceHit gap_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, gap_ray, TEST_HINGE_RAY_MAX, &gap_hit));
    TEST_CHECK_TRUE(context, gap_hit.distance > closed_dist + FPS_F32_ONE);

    Ray3 angled_ray = ray3_create(
        vec3_create(TEST_HINGE_ANGLED_LEAF_X, TEST_HINGE_EYE_Y, TEST_HINGE_RAY_ORIGIN_Z),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    FpsSurfaceHit angled_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, angled_ray, TEST_HINGE_RAY_MAX, &angled_hit));
    TEST_CHECK_TRUE(context, angled_hit.hit);
    TEST_CHECK_U32_EQ(context, angled_hit.surface.kind, (uint32_t)FPS_SURFACE_DOOR);
    TEST_CHECK_FLOAT_NEAR(context, fabsf(angled_hit.normal.x), TEST_HINGE_NORMAL_COS_45, TEST_HINGE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, fabsf(angled_hit.normal.z), TEST_HINGE_NORMAL_COS_45, TEST_HINGE_EPSILON);

    door->current_angle_deg = TEST_HINGE_PASS_ANGLE_DEG;
    door->target_angle_deg = TEST_HINGE_PASS_ANGLE_DEG;
    Vec3 gap_pos = {0};
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(
        &hospital,
        vec3_create(TEST_HINGE_MOVE_GAP_X, FPS_F32_ZERO, TEST_HINGE_RAY_ORIGIN_Z),
        vec3_create(TEST_HINGE_MOVE_GAP_X, FPS_F32_ZERO, TEST_HINGE_DOOR_Z + FPS_F32_ONE),
        TEST_HINGE_OBSTACLE_RADIUS, &gap_pos));
    TEST_CHECK_FLOAT_NEAR(context, gap_pos.z, TEST_HINGE_DOOR_Z + FPS_F32_ONE, TEST_HINGE_EPSILON);

    door->current_angle_deg = TEST_HINGE_FULL_ANGLE_DEG;
    door->target_angle_deg = TEST_HINGE_FULL_ANGLE_DEG;
    door->is_open = true;
    FpsSurfaceHit open_center_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, center_ray, TEST_HINGE_RAY_MAX, &open_center_hit));
    TEST_CHECK_TRUE(context, open_center_hit.distance > closed_dist + FPS_F32_ONE);

    Ray3 leaf_ray = ray3_create(
        vec3_create(FPS_F32_ZERO, TEST_HINGE_EYE_Y, TEST_HINGE_SWUNG_LEAF_Z),
        vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO));
    FpsSurfaceHit leaf_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, leaf_ray, TEST_HINGE_RAY_MAX, &leaf_hit));
    TEST_CHECK_TRUE(context, leaf_hit.hit);
    TEST_CHECK_U32_EQ(context, leaf_hit.surface.kind, (uint32_t)FPS_SURFACE_DOOR);

    FpsHingedObjectState pos_dir = {0};
    FpsHingedObjectState neg_dir = {0};
    TEST_CHECK_OK(context, fps_hinged_object_init_default_door(&pos_dir, door->position, FPS_F32_ZERO, true));
    neg_dir = pos_dir;
    neg_dir.open_direction = FPS_HINGE_DIR_NEGATIVE;
    neg_dir.current_angle_deg = -TEST_HINGE_FULL_ANGLE_DEG;
    FpsHingedPose pos_pose = {0};
    FpsHingedPose neg_pose = {0};
    TEST_CHECK_OK(context, fps_hinged_object_compute_pose(&pos_dir, &pos_pose));
    TEST_CHECK_OK(context, fps_hinged_object_compute_pose(&neg_dir, &neg_pose));
    TEST_CHECK_TRUE(context, pos_pose.handle_world_position.z < door->position.z);
    TEST_CHECK_TRUE(context, neg_pose.handle_world_position.z > door->position.z);
}

static void test_hinge_obstruction_and_fast_close(TestCaseContext *context)
{
    FpsHingedObjectState st = {0};
    Vec3 door_pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HINGE_DOOR_Z);
    TEST_CHECK_OK(context, fps_hinged_object_init_default_door(&st, door_pos, FPS_F32_ZERO, true));
    st.target_angle_deg = FPS_F32_ZERO;
    st.obstruction_policy = FPS_HINGE_OBSTRUCT_STOP;

    FpsHingeObstacle body = { door_pos, TEST_HINGE_OBSTACLE_RADIUS };
    uint32_t nav_rev = FPS_U32_ONE;
    TEST_CHECK_OK(context, fps_hinged_object_step(&st, TEST_HINGE_FAST_CLOSE_DT, &body, SIZE_ONE, &nav_rev));
    TEST_CHECK_TRUE(context, st.obstructed);
    TEST_CHECK_FALSE(context, st.is_moving);
    TEST_CHECK_TRUE(context, st.current_angle_deg > FPS_F32_ZERO);
    TEST_CHECK_TRUE(context, st.current_angle_deg < TEST_HINGE_FULL_ANGLE_DEG);

    FpsHingedPose stop_pose = {0};
    TEST_CHECK_OK(context, fps_hinged_object_compute_pose(&st, &stop_pose));
    TEST_CHECK_FALSE(context, fps_hinged_object_circle_overlaps_obb(
        body.position, body.radius, stop_pose.world_transform, stop_pose.local_bounds));

    TEST_CHECK_OK(context, fps_hinged_object_init_default_door(&st, door_pos, FPS_F32_ZERO, true));
    st.target_angle_deg = FPS_F32_ZERO;
    st.obstruction_policy = FPS_HINGE_OBSTRUCT_REOPEN;
    TEST_CHECK_OK(context, fps_hinged_object_step(&st, TEST_HINGE_FAST_CLOSE_DT, &body, SIZE_ONE, &nav_rev));
    TEST_CHECK_TRUE(context, st.obstructed);
    TEST_CHECK_TRUE(context, st.is_moving);
    TEST_CHECK_TRUE(context, st.is_open);
    TEST_CHECK_FLOAT_NEAR(context, st.target_angle_deg, TEST_HINGE_FULL_ANGLE_DEG, TEST_HINGE_EPSILON);

    TEST_CHECK_OK(context, fps_hinged_object_step(&st, TEST_HINGE_FAST_CLOSE_DT, NULL, SIZE_ZERO, &nav_rev));
    TEST_CHECK_FALSE(context, st.is_moving);
    TEST_CHECK_FLOAT_NEAR(context, st.current_angle_deg, TEST_HINGE_FULL_ANGLE_DEG, TEST_HINGE_EPSILON);
}

static void test_hinge_nav_normal_decal_and_parent(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    FpsMonsterNavPath nav = {0};
    TEST_CHECK_OK(context, fps_monster_nav_init(&nav));
    Vec3 mon_pos = vec3_create(TEST_HINGE_MONSTER_X, FPS_F32_ZERO, TEST_HINGE_MONSTER_Z);
    Vec3 tgt_pos = vec3_create(TEST_HINGE_TARGET_X, FPS_F32_ZERO, TEST_HINGE_TARGET_Z);
    TEST_CHECK_OK(context, fps_monster_nav_update_path(&nav, &hospital, mon_pos, tgt_pos, hospital.nav_revision));
    TEST_CHECK_FALSE(context, nav.has_path);
    TEST_CHECK_U32_EQ(context, nav.waypoint_count, FPS_U32_ZERO);

    FpsHospitalDoor *door2 = &hospital.doors[FPS_U32_TWO];
    door2->has_hinge_state = true;
    door2->has_explicit_angle = true;
    door2->current_angle_deg = TEST_HINGE_SUB_PASSABLE_DEG;
    door2->target_angle_deg = TEST_HINGE_HALF_ANGLE_DEG;
    door2->is_moving = true;
    uint32_t prior_rev = hospital.nav_revision;
    TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_HINGE_STEP_DT, NULL, SIZE_ZERO));
    TEST_CHECK_TRUE(context, hospital.nav_revision > prior_rev);
    TEST_CHECK_TRUE(context, fps_hinged_object_door_is_passable(door2));
    TEST_CHECK_OK(context, fps_monster_nav_update_path(&nav, &hospital, mon_pos, tgt_pos, hospital.nav_revision));
    TEST_CHECK_U32_EQ(context, nav.last_nav_revision, hospital.nav_revision);
    TEST_CHECK_FALSE(context, nav.has_path);
    TEST_CHECK_U32_EQ(context, nav.waypoint_count, FPS_U32_ZERO);

    FpsHingedObjectState parent_rot = {0};
    FpsHingedPose parent_pose = {0};
    TEST_CHECK_OK(context, fps_hinged_object_from_door(&hospital.doors[FPS_U32_ONE], false, FPS_ROOM_EXTENTS_Y, &parent_rot));
    TEST_CHECK_FLOAT_NEAR(context, parent_rot.parent_yaw_deg, TEST_HINGE_FULL_ANGLE_DEG, TEST_HINGE_EPSILON);
    TEST_CHECK_OK(context, fps_hinged_object_compute_pose(&parent_rot, &parent_pose));
    TEST_CHECK_TRUE(context, (parent_pose.world_bounds.max.z - parent_pose.world_bounds.min.z) > FPS_F32_TWO);

    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(context, tracking_allocator_init(&tracker, context->allocator, &alloc));
    FpsImpactPool pool = {0};
    FpsDecalConfig dcfg = {
        TEST_HINGE_DECAL_CAP, TEST_HINGE_DECAL_TTL, FPS_F32_ONE, TEST_HINGE_EPSILON,
        FPS_DECAL_SIZE_CONCRETE, FPS_DECAL_SIZE_METAL, FPS_DECAL_SIZE_WOOD, FPS_DECAL_SIZE_FLESH
    };
    TEST_CHECK_OK(context, fps_impact_pool_init(&pool, alloc, &dcfg));
    FpsFeedbackEvent impact = {
        .kind = FPS_FEEDBACK_IMPACT,
        .shot_id = U64_ONE,
        .material = (uint32_t)FPS_MATERIAL_WOOD,
        .target = {(uint32_t)FPS_SURFACE_DOOR, FPS_U32_ZERO, FPS_U32_ONE, FPS_U32_ZERO},
        .position = vec3_create(FPS_F32_HALF, TEST_HINGE_EYE_Y, TEST_HINGE_DOOR_Z - FPS_HOSPITAL_WALL_HALF_THICK),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE)
    };
    TEST_CHECK_OK(context, fps_impact_pool_add(&pool, &impact, &hospital));
    TEST_CHECK_U64_EQ(context, (uint64_t)pool.active_count, U64_ONE);
    Vec3 closed_decal_pos = pool.entries[INDEX_FIRST].world_position;

    hospital.doors[FPS_U32_ZERO].has_hinge_state = true;
    hospital.doors[FPS_U32_ZERO].has_explicit_angle = true;
    hospital.doors[FPS_U32_ZERO].current_angle_deg = TEST_HINGE_FULL_ANGLE_DEG;
    hospital.doors[FPS_U32_ZERO].target_angle_deg = TEST_HINGE_FULL_ANGLE_DEG;
    hospital.doors[FPS_U32_ZERO].is_open = true;
    TEST_CHECK_OK(context, fps_impact_pool_update(&pool, TEST_HINGE_STEP_DT, &hospital));
    TEST_CHECK_TRUE(context, pool.entries[INDEX_FIRST].is_active);
    Vec3 open_decal_pos = pool.entries[INDEX_FIRST].world_position;
    TEST_CHECK_TRUE(context, vec3_distance(closed_decal_pos, open_decal_pos) > FPS_F32_ONE);
    TEST_CHECK_FLOAT_NEAR(context, fabsf(pool.entries[INDEX_FIRST].world_normal.x), FPS_F32_ONE, TEST_HINGE_EPSILON);

    TEST_CHECK_OK(context, fps_impact_pool_destroy(&pool));
    TEST_CHECK_U64_EQ(context, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static void test_hinge_invalid_arguments(TestCaseContext *context)
{
    FpsHingedObjectState st = {0};
    FpsHingedPose pose = {0};
    FpsHospital hospital = {0};
    TEST_CHECK_RESULT(context, fps_hinged_object_init_default_door(NULL, vec3_zero(), FPS_F32_ZERO, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_init_default_door(&st, vec3_create(NAN, FPS_F32_ZERO, FPS_F32_ZERO), FPS_F32_ZERO, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_from_door(NULL, true, FPS_ROOM_EXTENTS_Y, &st), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_apply_to_door(NULL, &hospital.doors[FPS_U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_from_prop(NULL, &st), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_apply_to_prop(NULL, &hospital.prop_instances[FPS_U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_compute_pose(NULL, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_compute_pose(&st, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_step(NULL, FPS_F32_ONE, NULL, SIZE_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_step(&st, -FPS_F32_ONE, NULL, SIZE_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hinged_object_step_hospital(NULL, FPS_F32_ONE, NULL, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc HINGE_CASES[] = {
    {TEST_CASE_HINGE_ANGLES_AND_DIRS, test_hinge_angles_and_directions},
    {TEST_CASE_HINGE_OBSTRUCTION_FAST_CLOSE, test_hinge_obstruction_and_fast_close},
    {TEST_CASE_HINGE_NAV_NORMAL_DECAL_PARENT, test_hinge_nav_normal_decal_and_parent},
    {TEST_CASE_HINGE_INVALID_ARGS, test_hinge_invalid_arguments}
};

static const TestSuiteDesc HINGE_SUITE = {
    TEST_FPS_HINGE_SUITE_NAME,
    HINGE_CASES,
    sizeof(HINGE_CASES) / sizeof(HINGE_CASES[INDEX_FIRST])
};

void test_fps_hinged_object_register_suite(TestRunner *runner)
{
    engine_result_ignore(test_runner_register_suite(runner, &HINGE_SUITE));
}
