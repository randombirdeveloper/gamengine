#ifndef TESTS_INTEGRATION_TEST_3D_EXPANSION_ZERO_REGRESSION_DEFS_H
#define TESTS_INTEGRATION_TEST_3D_EXPANSION_ZERO_REGRESSION_DEFS_H

#define TEST_3D_REGRESSION_SUITE_NAME "integration.3d_expansion_zero_regression"
#define TEST_3D_CASE_SCENES "3d_expansion_scenes_coexistence"
#define TEST_3D_CASE_HYBRID_SIM "3d_expansion_hybrid_simulation_and_passes"

#define TEST_PATH_SCENE_2D "data/scenes/vertical_slice_2d.scene"
#define TEST_PATH_SCENE_3D "data/scenes/vertical_slice_3d.scene"
#define TEST_VFS_ROOT_DOT "."

#define TEST_PASS_SHADOW_NAME "ShadowDepthPass"
#define TEST_PASS_FORWARD_NAME "ForwardLitPass"
#define TEST_PASS_SKYBOX_NAME "SkyboxPass"
#define TEST_PASS_SPRITE_NAME "SpriteBatchPass"
#define TEST_PASS_UI_NAME "UiCanvasPass"

#define TEST_EXPECTED_PASS_COUNT (5U)
#define TEST_EXPECTED_STEPS (30U)

#define TEST_GRAVITY_Y (-9.81f)
#define TEST_DELTA_T (0.016666f)
#define TEST_BODY_MASS (2.0f)
#define TEST_SPHERE_RADIUS (1.0f)
#define TEST_START_Y (4.0f)
#define TEST_RAY_DIST (50.0f)
#define TEST_EPSILON (0.05f)

#define TEST_GROUND_EXTENT (20.0f)
#define TEST_GROUND_THICKNESS (1.0f)
#define TEST_GROUND_POS_Y (-1.0f)
#define TEST_RAY_ORIGIN_Y (10.0f)
#define TEST_RAY_DIR_DOWN_Y (-1.0f)
#define TEST_EXPECTED_HIT_DIST (5.0f)

#define TEST_ENTITY_GROUND_ID (100U)
#define TEST_ENTITY_SPHERE_ID (101U)
#define TEST_ENTITY_GEN (1U)

#define TEST_AUDIO_EMITTER_Z (15.0f)
#define TEST_AUDIO_DIST_MIN (1.0f)
#define TEST_AUDIO_DIST_MAX (50.0f)

#define TEST_U32_ZERO (0U)
#define TEST_U32_ONE (1U)
#define TEST_FLOAT_ZERO (0.0f)
#define TEST_FLOAT_ONE (1.0f)

#endif
