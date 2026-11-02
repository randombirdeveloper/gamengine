#ifndef TESTS_ASSETS_TEST_LOADER_MESH_3D_DEFS_H
#define TESTS_ASSETS_TEST_LOADER_MESH_3D_DEFS_H

#define TEST_LOADER_MESH_3D_SUITE_NAME "assets.loader_mesh_3d"
#define TEST_LOADER_MESH_3D_CASE_NOMINAL "mesh_3d_load_nominal_and_leak"
#define TEST_LOADER_MESH_3D_CASE_GUARDS "mesh_3d_corrupt_and_guards"

#define TEST_LOADER_MESH_3D_V_COUNT 3U
#define TEST_LOADER_MESH_3D_I_COUNT 3U
#define TEST_LOADER_MESH_3D_SUBMESH_COUNT 1U
#define TEST_LOADER_MESH_3D_BAD_VERSION 99U
#define TEST_LOADER_MESH_3D_CASE_ALIGNMENT "unaligned_corrupt_ranges_and_oom"
#define TEST_LOADER_MESH_3D_BYTES (sizeof(Mesh3DHeaderDisk) + TEST_LOADER_MESH_3D_V_COUNT * sizeof(Vertex3D) + TEST_LOADER_MESH_3D_I_COUNT * sizeof(uint32_t) + sizeof(Submesh3D))
#define TEST_LOADER_MESH_3D_FAILURE_LIMIT 5U

#endif
