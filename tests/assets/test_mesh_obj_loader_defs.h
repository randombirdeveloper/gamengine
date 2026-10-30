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

#endif
