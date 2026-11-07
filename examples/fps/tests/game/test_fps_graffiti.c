#include "game/test_fps_graffiti.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_graffiti.h"
#include "game/fps_hospital.h"
#include "game/test_fps_graffiti_defs.h"

static void test_graffiti_init(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_graffiti_init(NULL, NULL, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsGraffitiManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_graffiti_init(&mgr, &hospital, false));

    uint32_t count = fps_graffiti_get_count(&mgr);
    TEST_CHECK_TRUE(ctx, count >= TEST_FPS_GRAFFITI_MIN_EXPECTED_DECALS);
    TEST_CHECK_TRUE(ctx, count <= TEST_FPS_GRAFFITI_MAX_EXPECTED_DECALS);

    for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
        const FpsGraffitiDecal *decal = NULL;
        TEST_CHECK_OK(ctx, fps_graffiti_get_decal(&mgr, i, &decal));
        TEST_CHECK_TRUE(ctx, decal != NULL);
        if (decal == NULL) {
            continue;
        }
        TEST_CHECK_TRUE(ctx, decal->is_active);
        float norm_len = vec3_length(decal->world_normal);
        TEST_CHECK_FLOAT_NEAR(ctx, norm_len, FPS_F32_ONE, TEST_FPS_GRAFFITI_EPSILON);
        TEST_CHECK_TRUE(ctx, decal->uv_min_u >= FPS_F32_ZERO && decal->uv_min_u < FPS_F32_ONE);
        TEST_CHECK_TRUE(ctx, decal->uv_min_v >= FPS_F32_ZERO && decal->uv_min_v < FPS_F32_ONE);
        TEST_CHECK_TRUE(ctx, decal->uv_max_u > decal->uv_min_u);
        TEST_CHECK_TRUE(ctx, decal->uv_max_v > decal->uv_min_v);
    }

    const FpsGraffitiDecal *out_of_bounds = NULL;
    TEST_CHECK_RESULT(ctx, fps_graffiti_get_decal(&mgr, count + 10U, &out_of_bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_graffiti_clearance(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsGraffitiManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_graffiti_init(&mgr, &hospital, false));

    uint32_t count = fps_graffiti_get_count(&mgr);
    for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
        const FpsGraffitiDecal *decal = NULL;
        TEST_CHECK_OK(ctx, fps_graffiti_get_decal(&mgr, i, &decal));
        if (decal == NULL) {
            continue;
        }
        for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) {
            Vec3 door_pos = hospital.doors[d].position;
            float dx = decal->world_position.x - door_pos.x;
            float dz = decal->world_position.z - door_pos.z;
            float dist = sqrtf(dx * dx + dz * dz);
            TEST_CHECK_TRUE(ctx, dist >= (FPS_GRAFFITI_DOORWAY_CLEARANCE - TEST_FPS_GRAFFITI_EPSILON));
        }
    }
}

static void test_graffiti_locale(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsGraffitiManager mgr_en = {0};
    TEST_CHECK_OK(ctx, fps_graffiti_init(&mgr_en, &hospital, false));

    FpsGraffitiManager mgr_tr = {0};
    TEST_CHECK_OK(ctx, fps_graffiti_init(&mgr_tr, &hospital, true));

    bool found_en_text = false;
    bool found_tr_text = false;

    for (uint32_t i = U32_ZERO; i < mgr_en.decal_count; i += U32_ONE) {
        if (mgr_en.decals[i].cell_index == FPS_GRAFFITI_CELL_EN_BEHIND_YOU ||
            mgr_en.decals[i].cell_index == FPS_GRAFFITI_CELL_EN_RUN) {
            found_en_text = true;
            break;
        }
    }

    for (uint32_t i = U32_ZERO; i < mgr_tr.decal_count; i += U32_ONE) {
        if (mgr_tr.decals[i].cell_index == FPS_GRAFFITI_CELL_TR_ARKANDA ||
            mgr_tr.decals[i].cell_index == FPS_GRAFFITI_CELL_TR_KACMA) {
            found_tr_text = true;
            break;
        }
    }

    TEST_CHECK_TRUE(ctx, found_en_text);
    TEST_CHECK_TRUE(ctx, found_tr_text);
}

static void test_graffiti_extract(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsGraffitiManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_graffiti_init(&mgr, &hospital, false));

    TEST_CHECK_RESULT(ctx, fps_graffiti_extract_instances(NULL, NULL, 0, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DecalPassInstance instances[FPS_GRAFFITI_MAX_DECALS] = {0};
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, fps_graffiti_extract_instances(&mgr, instances, FPS_GRAFFITI_MAX_DECALS, &count));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)count, mgr.decal_count);

    for (size_t i = SIZE_ZERO; i < count; i += SIZE_ONE) {
        TEST_CHECK_U32_EQ(ctx, instances[i].vertex_count, FPS_GRAFFITI_QUAD_VERTS);
        TEST_CHECK_FLOAT_NEAR(ctx, instances[i].alpha, FPS_GRAFFITI_ALPHA_FULL, TEST_FPS_GRAFFITI_EPSILON);
        TEST_CHECK_TRUE(ctx, instances[i].size > FPS_F32_ZERO);
    }

    size_t small_cap = 3;
    size_t capped_count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, fps_graffiti_extract_instances(&mgr, instances, small_cap, &capped_count));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)capped_count, (uint32_t)small_cap);
}

void test_fps_graffiti_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_GRAFFITI_CASE_INIT, test_graffiti_init},
        {TEST_FPS_GRAFFITI_CASE_CLEARANCE, test_graffiti_clearance},
        {TEST_FPS_GRAFFITI_CASE_LOCALE, test_graffiti_locale},
        {TEST_FPS_GRAFFITI_CASE_EXTRACT, test_graffiti_extract}
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_GRAFFITI_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
