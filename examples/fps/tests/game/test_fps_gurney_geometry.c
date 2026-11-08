#include "game/test_fps_gurney_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_gurney_geometry.h"
#include "game/fps_hospital_defs.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_scene_bindings.h"
#include "game/test_fps_gurney_geometry_defs.h"
#include "math/quat.h"

static FpsGurneyGeometryTuning tuning(void)
{
    return (FpsGurneyGeometryTuning){
        TEST_GURNEY_GEOMETRY_BED_BOTTOM,
        TEST_GURNEY_GEOMETRY_BED_THICKNESS,
        TEST_GURNEY_GEOMETRY_CHASSIS_HEIGHT,
        TEST_GURNEY_GEOMETRY_WHEEL_RADIUS,
        TEST_GURNEY_GEOMETRY_CLEARANCE};
}

static EngineResult setup_hospital(FpsHospital *hospital)
{
    EngineResult status = fps_hospital_init(hospital);
    if (status != ENGINE_RESULT_OK) { return status; }
    hospital->prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance *prop = &hospital->prop_instances[FPS_U32_ZERO];
    *prop = (FpsHospitalPropInstance){0};
    prop->room_index = FPS_U32_ZERO;
    prop->model_kind = FPS_HOSPITAL_PROP_GURNEY;
    prop->role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    prop->generation = FPS_U32_ONE;
    prop->position = hospital->rooms[FPS_U32_ZERO].center;
    prop->rotation = quat_identity();
    prop->scale = vec3_one();
    prop->dimensions = vec3_create(
        TEST_GURNEY_GEOMETRY_DIM_X,
        TEST_GURNEY_GEOMETRY_DIM_Y,
        TEST_GURNEY_GEOMETRY_DIM_Z);
    return ENGINE_RESULT_OK;
}

static void test_build(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsGurneyGeometryTuning geometry_tuning = tuning();
    TEST_CHECK_OK(context, setup_hospital(&hospital));
    FpsGurneyGeometry geometry = {0};
    TEST_CHECK_OK(context, fps_gurney_geometry_build(
        &hospital.prop_instances[FPS_U32_ZERO], &geometry_tuning, &geometry));
    TEST_CHECK_TRUE(context, geometry.bed_local_bounds.min.y > geometry.chassis_local_bounds.max.y);
    TEST_CHECK_TRUE(context, geometry.hide_local_bounds.min.y < geometry.hide_local_bounds.max.y);
    TEST_CHECK_TRUE(context, geometry.sweep_radius > TEST_GURNEY_GEOMETRY_DIM_X * FPS_F32_HALF);
    Vec3 hide_position = {0};
    TEST_CHECK_OK(context, fps_gurney_geometry_hide_position(
        &hospital.prop_instances[FPS_U32_ZERO], &geometry_tuning, &hide_position));
    TEST_CHECK_TRUE(context, hide_position.y > geometry.chassis_local_bounds.max.y);
    TEST_CHECK_TRUE(context, hide_position.y < geometry.bed_local_bounds.min.y);
}

static void test_sweep(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsGurneyGeometryTuning geometry_tuning = tuning();
    TEST_CHECK_OK(context, setup_hospital(&hospital));
    FpsHospitalPropInstance *prop = &hospital.prop_instances[FPS_U32_ZERO];
    Vec3 desired = vec3_add(prop->position,
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_GURNEY_GEOMETRY_MOVE_DISTANCE));
    Vec3 corrected = {0};
    bool blocked = false;
    TEST_CHECK_OK(context, fps_gurney_geometry_resolve_movement(&hospital, FPS_U32_ZERO,
        &geometry_tuning, desired, &corrected, &blocked));
    TEST_CHECK_TRUE(context, blocked);
    TEST_CHECK_TRUE(context, corrected.z < desired.z - TEST_GURNEY_GEOMETRY_EPSILON);
    bool clear = false;
    TEST_CHECK_OK(context, fps_gurney_geometry_pose_clear(
        &hospital, FPS_U32_ZERO, &geometry_tuning, &clear));
    TEST_CHECK_TRUE(context, clear);
    bool rotated = false;
    TEST_CHECK_OK(context, fps_gurney_geometry_try_rotate(&hospital, FPS_U32_ZERO,
        &geometry_tuning, TEST_GURNEY_GEOMETRY_ROTATE_DEGREES, &rotated));
    TEST_CHECK_TRUE(context, rotated);
    prop->position.z = hospital.rooms[FPS_U32_ZERO].center.z + hospital.rooms[FPS_U32_ZERO].extents.z;
    float blocked_yaw = prop->yaw_degrees;
    TEST_CHECK_OK(context, fps_gurney_geometry_try_rotate(&hospital, FPS_U32_ZERO,
        &geometry_tuning, TEST_GURNEY_GEOMETRY_ROTATE_DEGREES, &rotated));
    TEST_CHECK_FALSE(context, rotated);
    TEST_CHECK_FLOAT_NEAR(context, prop->yaw_degrees, blocked_yaw, TEST_GURNEY_GEOMETRY_EPSILON);
    TEST_CHECK_OK(context, fps_gurney_geometry_pose_clear(
        &hospital, FPS_U32_ZERO, &geometry_tuning, &clear));
    TEST_CHECK_FALSE(context, clear);
}

static void test_invalid(TestCaseContext *context)
{
    FpsGurneyGeometry geometry = {0};
    FpsGurneyGeometryTuning geometry_tuning = tuning();
    TEST_CHECK_OK(context, fps_gurney_geometry_tuning_validate(&geometry_tuning));
    TEST_CHECK_RESULT(context, fps_gurney_geometry_tuning_validate(NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_geometry_build(NULL, &geometry_tuning, &geometry),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    geometry_tuning.chassis_height_ratio = geometry_tuning.bed_bottom_ratio;
    TEST_CHECK_RESULT(context, fps_gurney_geometry_tuning_validate(&geometry_tuning),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    geometry_tuning = tuning();
    geometry_tuning.bed_bottom_ratio = NAN;
    FpsHospitalPropInstance prop = {0};
    TEST_CHECK_RESULT(context, fps_gurney_geometry_build(&prop, &geometry_tuning, &geometry),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_gurney_geometry_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_GURNEY_GEOMETRY_BUILD, test_build},
        {TEST_GURNEY_GEOMETRY_SWEEP, test_sweep},
        {TEST_GURNEY_GEOMETRY_INVALID, test_invalid}
    };
    const TestSuiteDesc suite = {TEST_GURNEY_GEOMETRY_SUITE, cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
