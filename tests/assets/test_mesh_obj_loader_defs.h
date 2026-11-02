#ifndef TESTS_ASSETS_TEST_MESH_OBJ_LOADER_DEFS_H
#define TESTS_ASSETS_TEST_MESH_OBJ_LOADER_DEFS_H

#define TEST_MESH_OBJ_LOADER_SUITE_NAME "assets.mesh_obj_loader"
#define TEST_MESH_OBJ_LOADER_CASE_NOMINAL "obj_loader_nominal_and_leak"
#define TEST_MESH_OBJ_LOADER_CASE_GUARDS "obj_loader_guards_and_corrupt"
#define TEST_MESH_OBJ_LOADER_CASE_OOM "obj_loader_oom_sweep"

#define TEST_MESH_OBJ_CUBE_TEXT \
    "v -1.0 -1.0 1.0\n" \
    "v 1.0 -1.0 1.0\n" \
    "v -1.0 1.0 1.0\n" \
    "v 1.0 1.0 1.0\n" \
    "f 1 2 3\n" \
    "f 3 2 4\n"

#define TEST_MESH_OBJ_EXPECTED_V 4U
#define TEST_MESH_OBJ_EXPECTED_I 6U
#define TEST_MESH_OBJ_CASE_LARGE "complete_large_mesh_negative_indices_and_corrupt_input"
#define TEST_MESH_OBJ_LARGE_FACES 5000U
#define TEST_MESH_OBJ_TRIANGLE_INDICES 3U
#define TEST_MESH_OBJ_PREFIX "v 0e0 0 0\nv 1e0 0 0\nv 0 1e0 0\n"
#define TEST_MESH_OBJ_NEGATIVE_FACE "f -3 -2 -1\n"
#define TEST_MESH_OBJ_BAD_INDEX "v 0 0 0\nf 1 2 42949672960\n"
#define TEST_MESH_OBJ_BAD_FLOAT "v 1e9999 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3\n"
#define TEST_MESH_OBJ_BAD_LINE "v 0 0\nv 0 1 0\nv 0 0 1\nf 1 2 3\n"
#define TEST_MESH_OBJ_POLYGON "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv -1 0 0\nf -5 -4 -3 -2 -1\n"
#define TEST_MESH_OBJ_POLYGON_INDICES 9U

#endif
